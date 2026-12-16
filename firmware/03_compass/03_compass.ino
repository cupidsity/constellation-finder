#include <Arduino_GFX_Library.h>
#include <Adafruit_BNO08x.h>
#include "FreeSansBold36pt7b.h"
#include "FreeSansBold18pt7b.h"
#include "FreeSans12pt7b.h"

#define BNO_RX   1
#define BNO_TX   3
#define BNO_RST  12
#define BNO_BAUD 3000000
#define LCD_BL   5

#define BG      RGB565(6, 8, 22)
#define DIM     RGB565(70, 78, 110)
#define SOFT    RGB565(170, 178, 205)
#define WHITE   RGB565(240, 242, 250)
#define RED     RGB565(255, 70, 70)
#define PINK    RGB565(255, 79, 163)
#define GREEN   RGB565(90, 220, 140)
#define AMBER   RGB565(255, 190, 80)

const int CX = 206;
const int CY = 206;

Arduino_DataBus *bus = new Arduino_ESP32QSPI(21, 40, 46, 45, 42, 41);
Arduino_GFX *panel = new Arduino_SPD2010(bus, GFX_NOT_DEFINED);
Arduino_Canvas *gfx = new Arduino_Canvas(412, 412, panel, 0, 0, 0);

HardwareSerial IMU(2);
Adafruit_BNO08x bno(-1);
sh2_SensorValue_t value;

bool ready = false;
bool driverOpen = false;
bool tryNow = true;
bool calSaved = false;
uint32_t lastEvent = 0;
uint32_t lastTry = 0;
uint32_t lastDraw = 0;
uint32_t goodSince = 0;

float smoothSin = 0, smoothCos = 1;
float heading = 0;
float elevation = 0;
uint8_t accuracy = 0;
bool haveData = false;
bool displayOk = false;

void openPort() {
  // explicit pins: UART2's default pins on the S3 are the USB pins
  IMU.end();
  IMU.setRxBufferSize(2048);
  IMU.begin(BNO_BAUD, SERIAL_8N1, BNO_RX, BNO_TX);
}

void resetSensor() {
  pinMode(BNO_RST, OUTPUT);
  digitalWrite(BNO_RST, LOW);
  delay(10);
  digitalWrite(BNO_RST, HIGH);
  delay(300);
}

bool sensorTalks() {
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

void startSensor() {
  Serial.println("starting BNO085...");
  if (driverOpen) {
    sh2_close();
    driverOpen = false;
  }
  openPort();
  resetSensor();
  if (!sensorTalks()) {
    Serial.println("no bytes from the BNO085");
    return;
  }
  driverOpen = true;
  ready = bno.begin_UART(&IMU);
  if (!ready) {
    Serial.println("BNO085 begin failed");
    return;
  }
  bno.enableReport(SH2_ROTATION_VECTOR, 50000);
  Serial.println("BNO085 ready");
  lastEvent = millis();
}

void readSensor() {
  if (!ready) {
    if (tryNow || millis() - lastTry >= 2000) {
      tryNow = false;
      lastTry = millis();
      startSensor();
    }
    return;
  }

  if (bno.wasReset()) bno.enableReport(SH2_ROTATION_VECTOR, 50000);

  for (int n = 0; n < 4 && IMU.available(); n++) {
    if (!bno.getSensorEvent(&value) || value.sensorId != SH2_ROTATION_VECTOR) continue;
    lastEvent = millis();
    float r = value.un.rotationVector.real;
    float i = value.un.rotationVector.i;
    float j = value.un.rotationVector.j;
    float k = value.un.rotationVector.k;
    float east  = 2.0f * (i * j - r * k);
    float north = 1.0f - 2.0f * (i * i + k * k);
    float up    = 2.0f * (j * k + r * i);
    float len = sqrtf(east * east + north * north);
    if (len > 0.05f) {
      smoothSin = smoothSin * 0.6f + (east / len) * 0.4f;
      smoothCos = smoothCos * 0.6f + (north / len) * 0.4f;
    }
    heading = fmodf(atan2f(smoothSin, smoothCos) * RAD_TO_DEG + 360.0f, 360.0f);
    elevation = asinf(constrain(up, -1.0f, 1.0f)) * RAD_TO_DEG;
    accuracy = value.status & 0x03;
    haveData = true;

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
    Serial.println("no data for 1 s: restarting the BNO085");
    ready = false;
    tryNow = true;
  }
}

void polar(float deg, float radius, int &x, int &y) {
  float a = deg * DEG_TO_RAD;
  x = CX + radius * sinf(a);
  y = CY - radius * cosf(a);
}

void thickLine(float deg, float r0, float r1, float width, uint16_t color) {
  float a = deg * DEG_TO_RAD;
  float dx = cosf(a) * width / 2, dy = sinf(a) * width / 2;
  float x0 = CX + r0 * sinf(a), y0 = CY - r0 * cosf(a);
  float x1 = CX + r1 * sinf(a), y1 = CY - r1 * cosf(a);
  gfx->fillTriangle(x0 - dx, y0 - dy, x0 + dx, y0 + dy, x1 + dx, y1 + dy, color);
  gfx->fillTriangle(x0 - dx, y0 - dy, x1 - dx, y1 - dy, x1 + dx, y1 + dy, color);
}

void centeredText(const char *text, int x, int y, const GFXfont *font, uint16_t color) {
  int16_t bx, by;
  uint16_t bw, bh;
  gfx->setFont(font);
  gfx->getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
  gfx->setTextColor(color);
  gfx->setCursor(x - bw / 2 - bx, y - bh / 2 - by);
  gfx->print(text);
}

const char *compassPoint(float h) {
  static const char *points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return points[(int)((h + 22.5f) / 45.0f) % 8];
}

void drawDial() {
  for (int d = 0; d < 360; d += 5) {
    float a = d - heading;
    if (d % 30 == 0) thickLine(a, 178, 200, 4, d == 0 ? RED : WHITE);
    else if (d % 10 == 0) thickLine(a, 186, 200, 2, SOFT);
    else thickLine(a, 192, 200, 1.5, DIM);
  }

  static const char *cardinals[] = {"N", "E", "S", "W"};
  for (int q = 0; q < 4; q++) {
    int x, y;
    polar(q * 90 - heading, 150, x, y);
    centeredText(cardinals[q], x, y, &FreeSansBold18pt7b, q == 0 ? RED : WHITE);
  }

  char label[4];
  for (int d = 30; d < 360; d += 30) {
    if (d % 90 == 0) continue;
    int x, y;
    polar(d - heading, 152, x, y);
    snprintf(label, sizeof(label), "%d", d);
    centeredText(label, x, y, &FreeSans12pt7b, DIM);
  }
}

void drawPointer() {
  gfx->fillTriangle(CX, 34, CX - 13, 8, CX + 13, 8, PINK);
}

void drawReadout() {
  char text[16];
  snprintf(text, sizeof(text), "%d", ((int)lroundf(heading)) % 360);
  int16_t bx, by;
  uint16_t bw, bh;
  gfx->setFont(&FreeSansBold36pt7b);
  gfx->getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
  int left = CX - bw / 2 - bx;
  int base = CY + 6;
  gfx->setTextColor(WHITE);
  gfx->setCursor(left, base);
  gfx->print(text);
  gfx->drawCircle(left + bx + bw + 9, base + by + 7, 6, WHITE);
  gfx->drawCircle(left + bx + bw + 9, base + by + 7, 5, WHITE);

  centeredText(compassPoint(heading), CX, CY + 42, &FreeSansBold18pt7b, PINK);

  snprintf(text, sizeof(text), "tilt %+d", (int)lroundf(elevation));
  centeredText(text, CX, CY + 82, &FreeSans12pt7b, SOFT);

  uint16_t dotColor = accuracy == 3 ? GREEN : AMBER;
  for (int n = 0; n < 3; n++) {
    int x = CX - 18 + n * 18;
    if (n < accuracy) gfx->fillCircle(x, CY - 78, 5, dotColor);
    else gfx->drawCircle(x, CY - 78, 5, DIM);
  }
}

void drawWaiting() {
  centeredText("starting", CX, CY - 10, &FreeSansBold18pt7b, SOFT);
  centeredText("compass...", CX, CY + 30, &FreeSansBold18pt7b, SOFT);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n03_compass");

  displayOk = gfx->begin();
  if (!displayOk) {
    Serial.println("display begin failed: set Tools > PSRAM to OPI PSRAM");
    return;
  }
  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  gfx->setTextWrap(false);
  gfx->fillScreen(BG);
  drawWaiting();
  gfx->flush();
}

void loop() {
  readSensor();
  if (!displayOk || millis() - lastDraw < 40) return;
  lastDraw = millis();

  gfx->fillScreen(BG);
  if (haveData) {
    drawDial();
    drawPointer();
    drawReadout();
  } else {
    drawWaiting();
  }
  gfx->flush();
}
