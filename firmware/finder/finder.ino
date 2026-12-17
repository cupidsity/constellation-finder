#include <Arduino_GFX_Library.h>
#include <Adafruit_BNO08x.h>
#include "touch.h"
#include "taps.h"
#include <Preferences.h>
#include <Wire.h>
#include "sky_data.h"
#include "sky_math.h"
#include "gps.h"
#include "wmm.h"
#include "battery.h"
#include "ui.h"

#define BNO_RX   1
#define BNO_TX   3
#define BNO_RST  12
#define BNO_BAUD 3000000
#define GPS_RX   44
#define GPS_TX   43
#define GPS_BAUD 115200
#define I2C_SDA  11
#define I2C_SCL  10
#define RTC_ADDR 0x51
#define LCD_BL   5
#define BUTTON   0
#define PWR_LATCH  7
#define PWR_BUTTON 6
#define BAT_ADC    8

Arduino_DataBus *bus = new Arduino_ESP32QSPI(21, 40, 46, 45, 42, 41);
Arduino_GFX *panel = new Arduino_SPD2010(bus, GFX_NOT_DEFINED);
Arduino_Canvas *gfx = new Arduino_Canvas(412, 412, panel, 0, 0, 0);
FinderUi ui;

HardwareSerial IMU(2);
HardwareSerial GPS(1);
Adafruit_BNO08x bno(-1);
sh2_SensorValue_t value;
NmeaReader nmea;
Spd2010Touch touch;
TapCounter taps;
bool gpsCheck = false;
uint32_t lastTouchPoll = 0, lastRateMs = 0, lastRateBytes = 0, maxTouchGap = 0;
int gpsBytesPerSec = 0;
Preferences prefs;

bool imuReady = false, driverOpen = false, tryNow = true, calSaved = false;
uint32_t lastEvent = 0, lastTry = 0, goodSince = 0;
float qr = 1, qi = 0, qj = 0, qk = 0;
uint8_t accuracy = 0;
bool haveOrientation = false;

bool haveTime = false, rtcWritten = false;
double timeBase = 0;
uint32_t timeBaseMs = 0;
bool haveLocation = false, locationSaved = false;
double lat = 0, lon = 0, declination = 0;

int target = -1;
uint32_t pressStart = 0;
bool pressed = false;
uint32_t lastDraw = 0;
bool displayOk = false;

BatteryWatch battery;
uint32_t lastBattery = 0, lastBatteryLog = 0;
bool powerPressed = false, powerOffArmed = false;
uint32_t powerPressStart = 0, usbNoticeUntil = 0;

Vec3 starVec[SKY_STAR_COUNT];
Vec3 lineVec[sizeof(SKY_LINES) / sizeof(SKY_LINES[0])];
Vec3 labelVec[SKY_CONSTELLATION_COUNT];
Vec3 namedVec[SKY_NAMED_COUNT];

double utcNow() {
  return timeBase + (millis() - timeBaseMs) / 1000.0;
}

uint8_t bcd(int v) { return ((v / 10) << 4) | (v % 10); }
int unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

bool readRtc() {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)RTC_ADDR, (size_t)7) != 7) return false;
  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  if (r[0] & 0x80) return false;
  int year = 2000 + unbcd(r[6]);
  if (year < 2025) return false;
  timeBase = unixTime(year, unbcd(r[5] & 0x1F), unbcd(r[3] & 0x3F), unbcd(r[2] & 0x3F),
                      unbcd(r[1] & 0x7F), unbcd(r[0] & 0x7F));
  timeBaseMs = millis();
  return true;
}

void writeRtc(double utc) {
  int64_t t = (int64_t)utc;
  int64_t days = t / 86400;
  int secs = t % 86400;
  int64_t z = days + 719468, era = z / 146097;
  int doe = z - era * 146097;
  int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  int mp = (5 * doy + 2) / 153;
  int d = doy - (153 * mp + 2) / 5 + 1;
  int m = mp < 10 ? mp + 3 : mp - 9;
  int y = yoe + era * 400 + (m <= 2);
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(bcd(secs % 60));
  Wire.write(bcd(secs / 60 % 60));
  Wire.write(bcd(secs / 3600));
  Wire.write(bcd(d));
  Wire.write(0);
  Wire.write(bcd(m));
  Wire.write(bcd(y - 2000));
  Wire.endTransmission();
}

void updateDeclination() {
  double year = haveTime ? decimalYear(utcNow()) : 2026.0;
  declination = magneticDeclination(lat, lon, year);
}

void readGps() {
  while (GPS.available()) {
    nmea.feed(GPS.read(), millis());
  }
  GpsState &s = nmea.state;
  if (s.timeValid && s.utcAtMs != 0 && s.utcAtMs != timeBaseMs) {
    timeBase = s.utc;
    timeBaseMs = s.utcAtMs;
    haveTime = true;
    if (!rtcWritten && s.posValid) {
      writeRtc(s.utc);
      rtcWritten = true;
    }
  }
  if (s.posValid) {
    bool moved = !haveLocation || fabs(s.lat - lat) > 0.05 || fabs(s.lon - lon) > 0.05;
    lat = s.lat;
    lon = s.lon;
    haveLocation = true;
    if (moved) updateDeclination();
    if (!locationSaved) {
      prefs.putDouble("lat", lat);
      prefs.putDouble("lon", lon);
      locationSaved = true;
    }
  }
}

void openImuPort() {
  // explicit pins: UART2's default pins on the S3 are the USB pins
  IMU.end();
  IMU.setRxBufferSize(2048);
  IMU.begin(BNO_BAUD, SERIAL_8N1, BNO_RX, BNO_TX);
}

void resetImu() {
  pinMode(BNO_RST, OUTPUT);
  digitalWrite(BNO_RST, LOW);
  delay(10);
  digitalWrite(BNO_RST, HIGH);
  delay(300);
}

bool imuTalks() {
  if (IMU.available()) return true;
  const uint8_t softReset[] = {0x7E, 1, 5, 0, 1, 0, 1, 0x7E};
  for (uint8_t b : softReset) {
    IMU.write(b);
    delay(1);
  }
  uint32_t start = millis();
  while (millis() - start < 1000) {
    if (IMU.available()) return true;
    delay(5);
  }
  return false;
}

void startImu() {
  if (driverOpen) {
    sh2_close();
    driverOpen = false;
  }
  openImuPort();
  resetImu();
  if (!imuTalks()) {
    Serial.println("no bytes from the BNO085");
    return;
  }
  driverOpen = true;
  imuReady = bno.begin_UART(&IMU);
  if (!imuReady) {
    Serial.println("BNO085 begin failed");
    return;
  }
  bno.enableReport(SH2_ROTATION_VECTOR, 20000);
  lastEvent = millis();
}

void readImu() {
  if (!imuReady) {
    if (tryNow || millis() - lastTry >= 2000) {
      tryNow = false;
      lastTry = millis();
      startImu();
    }
    return;
  }
  if (bno.wasReset()) bno.enableReport(SH2_ROTATION_VECTOR, 20000);

  for (int n = 0; n < 8 && IMU.available(); n++) {
    if (!bno.getSensorEvent(&value) || value.sensorId != SH2_ROTATION_VECTOR) continue;
    lastEvent = millis();
    float r = value.un.rotationVector.real, i = value.un.rotationVector.i;
    float j = value.un.rotationVector.j, k = value.un.rotationVector.k;
    if (!haveOrientation) {
      qr = r; qi = i; qj = j; qk = k;
      haveOrientation = true;
    } else {
      if (qr * r + qi * i + qj * j + qk * k < 0) { r = -r; i = -i; j = -j; k = -k; }
      qr += (r - qr) * 0.5f; qi += (i - qi) * 0.5f; qj += (j - qj) * 0.5f; qk += (k - qk) * 0.5f;
      float len = sqrtf(qr * qr + qi * qi + qj * qj + qk * qk);
      qr /= len; qi /= len; qj /= len; qk /= len;
    }
    accuracy = value.status & 0x03;
    if (accuracy == 3) {
      if (!goodSince) goodSince = millis();
      if (!calSaved && millis() - goodSince > 3000) {
        calSaved = true;
        Serial.println(sh2_saveDcdNow() == SH2_OK ? "calibration saved" : "could not save calibration");
      }
    } else {
      goodSince = 0;
    }
  }
  if (millis() - lastEvent > 1000) {
    Serial.println("no IMU data for 1 s: restarting the BNO085");
    imuReady = false;
    tryNow = true;
  }
}

void precompute() {
  for (int s = 0; s < SKY_STAR_COUNT; s++)
    starVec[s] = equatorial(SKY_STARS[s].ra / 100.0f, SKY_STARS[s].dec / 100.0f);
  for (size_t p = 0; p < sizeof(SKY_LINES) / sizeof(SKY_LINES[0]); p++)
    if (SKY_LINES[p].ra != SKY_BREAK) lineVec[p] = equatorial(SKY_LINES[p].ra / 100.0f, SKY_LINES[p].dec / 100.0f);
  for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++)
    labelVec[c] = equatorial(SKY_CONSTELLATIONS[c].ra / 100.0f, SKY_CONSTELLATIONS[c].dec / 100.0f);
  for (int s = 0; s < SKY_NAMED_COUNT; s++)
    namedVec[s] = equatorial(SKY_NAMED[s].ra / 100.0f, SKY_NAMED[s].dec / 100.0f);
}

int nextTarget(const Mat3 &W) {
  for (int step = 1; step <= SKY_CONSTELLATION_COUNT; step++) {
    int c = (target + step + SKY_CONSTELLATION_COUNT) % SKY_CONSTELLATION_COUNT;
    if (SKY_CONSTELLATIONS[c].rank > 2) continue;
    float up = W.m[2][0] * labelVec[c].x + W.m[2][1] * labelVec[c].y + W.m[2][2] * labelVec[c].z;
    if (up > 0.1f) return c;
  }
  return -1;
}

void readButton(const Mat3 &W, bool skyReady) {
  bool down = digitalRead(BUTTON) == LOW;
  if (down && !pressed) {
    pressed = true;
    pressStart = millis();
  } else if (!down && pressed) {
    pressed = false;
    uint32_t held = millis() - pressStart;
    if (held > 800) target = -1;
    else if (held > 30 && skyReady) target = nextTarget(W);
    if (target >= 0) Serial.printf("finding %s\n", SKY_CONSTELLATIONS[target].name);
  }
}

void readBattery() {
  if (lastBattery && millis() - lastBattery < 2000) return;
  lastBattery = millis();
  uint32_t mv = 0;
  for (int n = 0; n < 16; n++) mv += analogReadMilliVolts(BAT_ADC);
  float v = mv / 16.0f * 3.0f / 1000.0f;
  battery.add(v, millis());
  if (millis() - lastBatteryLog > 10000) {
    lastBatteryLog = millis();
    Serial.printf("battery %.2f V (%d%%)%s\n", battery.volts, batteryPercent(battery.volts),
                  battery.charging ? ", charging" : "");
    Serial.printf("gps: hearing %d, %d strong, %s, %lu bytes received\n", nmea.state.heard, nmea.state.strong,
                  nmea.state.posValid ? "fix" : "no fix", (unsigned long)nmea.bytes);
    Serial.printf("touch: longest gap between checks %lu ms\n", (unsigned long)maxTouchGap);
    maxTouchGap = 0;
  }
}

void powerOff() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->flush();
  digitalWrite(LCD_BL, LOW);
  Serial.println("powering off");
  delay(100);
  digitalWrite(PWR_LATCH, LOW);
  delay(800);
  digitalWrite(PWR_LATCH, HIGH);
  digitalWrite(LCD_BL, HIGH);
  usbNoticeUntil = millis() + 2500;
}

void readPowerButton() {
  static bool releasedSinceBoot = false;
  bool down = digitalRead(PWR_BUTTON) == LOW;
  if (!releasedSinceBoot) {
    releasedSinceBoot = !down;
    return;
  }
  if (down && !powerPressed) {
    powerPressed = true;
    powerPressStart = millis();
  } else if (down && millis() - powerPressStart > 2000) {
    powerOffArmed = true;
  } else if (!down && powerPressed) {
    powerPressed = false;
    if (powerOffArmed) {
      powerOffArmed = false;
      powerOff();
    }
  }
}

void readTouch() {
  uint32_t now = millis();
  if (now - lastTouchPoll < 10) return;
  if (lastTouchPoll && now - lastTouchPoll > maxTouchGap) maxTouchGap = now - lastTouchPoll;
  lastTouchPoll = now;
  touch.poll(now);
  for (int n = 0; n < touch.eventCount; n++) {
    const Spd2010Touch::Event &e = touch.events[n];
    if (!e.press) {
      taps.onRelease(e.at);
      continue;
    }
    Serial.printf("touch at %d, %d\n", touch.x, touch.y);
    if (taps.onPress(e.at)) {
      gpsCheck = !gpsCheck;
      Serial.println(gpsCheck ? "GPS check screen on" : "GPS check screen off");
    }
  }
  touch.eventCount = 0;
}

void measureGpsRate() {
  if (millis() - lastRateMs < 1000) return;
  lastRateMs = millis();
  gpsBytesPerSec = nmea.bytes - lastRateBytes;
  lastRateBytes = nmea.bytes;
}

UiStatus currentStatus() {
  UiStatus s;
  s.accuracy = accuracy;
  s.gpsLive = nmea.state.posValid;
  s.haveLocation = haveLocation;
  s.batteryKnown = battery.volts > 0;
  s.batteryPct = batteryPercent(battery.volts);
  s.charging = battery.charging;
  s.sats = nmea.state.sats;
  s.gpsTalking = nmea.state.heardAtMs && millis() - nmea.state.heardAtMs < 5000;
  s.heard = nmea.state.heard;
  s.strong = nmea.state.strong;
  s.gpsBytesPerSec = gpsBytesPerSec;
  s.fixNow = nmea.state.fixNow && millis() - nmea.state.utcAtMs < 3000;
  if (nmea.state.timeValid && millis() - nmea.state.utcAtMs < 3000) {
    double t = nmea.state.utc + (millis() - nmea.state.utcAtMs) / 1000.0;
    s.utcSecOfDay = (int64_t)t % 86400;
  }
  return s;
}

void setup() {
  pinMode(PWR_LATCH, OUTPUT);
  digitalWrite(PWR_LATCH, HIGH);
  pinMode(PWR_BUTTON, INPUT_PULLUP);
  analogSetPinAttenuation(BAT_ADC, ADC_11db);
  Serial.begin(115200);
  delay(800);
  Serial.println("\nconstellation finder");
  pinMode(BUTTON, INPUT_PULLUP);

  Wire.begin(I2C_SDA, I2C_SCL);
  touch.begin(&Wire);
  for (int n = 0; n < 5; n++) {
    touch.poll(millis());
    delay(20);
  }
  Serial.println(touch.answered ? "touch controller answering" : "touch controller not answering");
  haveTime = readRtc();
  Serial.println(haveTime ? "time from RTC" : "no RTC time yet");

  prefs.begin("finder", false);
  if (prefs.isKey("lat")) {
    lat = prefs.getDouble("lat", 0);
    lon = prefs.getDouble("lon", 0);
    haveLocation = true;
    updateDeclination();
    Serial.println("using saved location");
  }

  GPS.setRxBufferSize(2048);
  GPS.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);

  precompute();

  displayOk = gfx->begin();
  uint16_t *background = (uint16_t *)ps_malloc(412 * 412 * 2);
  if (!displayOk || !background) {
    displayOk = false;
    Serial.println("display begin failed: set Tools > PSRAM to OPI PSRAM");
    return;
  }
  gfx->setTextWrap(false);
  ui.begin(gfx, gfx->getFramebuffer(), background);
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
}

void loop() {
  readGps();
  readImu();
  readTouch();
  measureGpsRate();
  readBattery();
  if (!displayOk || millis() - lastDraw < 30) return;
  lastDraw = millis();
  readPowerButton();

  bool skyReady = haveTime && haveLocation && haveOrientation;
  double lst = haveTime ? fmod(gmstDeg(utcNow()) + lon + 720.0, 360.0) : 0;
  SkyFrame f;
  f.declination = declination;
  f.W = worldFromEquatorial(lst, lat, declination);
  readButton(f.W, skyReady);

  UiStatus status = currentStatus();
  if (gpsCheck) {
    ui.drawGpsCheck(status);
  } else if (skyReady) {
    f.R = rotationFromQuat(qr, qi, qj, qk);
    f.M = bodyFromEquatorial(f.R, f.W);
    ui.drawSky(f, lineVec, starVec, labelVec, namedVec, target, status, millis());
  } else {
    ui.drawWaiting(status, haveOrientation);
  }
  readTouch();
  if (powerOffArmed) ui.drawPowerOffPrompt();
  else if (millis() < usbNoticeUntil) ui.drawUsbNotice();
  gfx->flush();
}
