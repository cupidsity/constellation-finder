#include <Adafruit_BNO08x.h>

#define BNO_RX   1
#define BNO_TX   3
#define BNO_RST  12
#define BNO_BAUD 3000000

HardwareSerial IMU(2);
Adafruit_BNO08x bno(-1);
sh2_SensorValue_t value;

bool ready = false;
bool driverOpen = false;
bool tryNow = true;
uint32_t restarts = 0;
uint32_t lastEvent = 0;
uint32_t lastTry = 0;
uint32_t lastPrint = 0;
uint32_t lastRate = 0;
uint32_t rateCount = 0;
uint32_t goodSince = 0;
bool calSaved = false;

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

const char *compassPoint(float heading) {
  static const char *points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return points[(int)((heading + 22.5f) / 45.0f) % 8];
}

void enableReports() {
  if (bno.enableReport(SH2_ROTATION_VECTOR, 50000)) {
    Serial.println("rotation vector on (every 50 ms)");
  } else {
    Serial.println("could not enable the rotation vector");
  }
}

void startSensor() {
  Serial.println("starting BNO085 over UART...");
  if (driverOpen) {
    sh2_close();
    driverOpen = false;
  }
  openPort();
  resetSensor();
  if (!sensorTalks()) {
    Serial.println("no bytes from the BNO085: check PS1 -> 3V3, SDA -> GPIO1, SCL -> GPIO3");
    return;
  }
  driverOpen = true;
  ready = bno.begin_UART(&IMU);
  if (!ready) {
    Serial.println("BNO085 begin failed");
    return;
  }
  Serial.println("BNO085 ready");
  enableReports();
  lastEvent = millis();
  lastRate = millis();
  rateCount = 0;
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n02_imu_uart: BNO085 over UART (RX = GPIO1, TX = GPIO3)");
}

void loop() {
  if (!ready) {
    if (tryNow || millis() - lastTry >= 2000) {
      tryNow = false;
      lastTry = millis();
      startSensor();
    }
    return;
  }

  if (bno.wasReset()) {
    Serial.println("BNO085 reset itself: turning reports back on");
    enableReports();
  }

  if (IMU.available() && bno.getSensorEvent(&value) &&
      value.sensorId == SH2_ROTATION_VECTOR) {
    rateCount++;
    lastEvent = millis();
    if ((value.status & 0x03) == 3) {
      if (!goodSince) goodSince = millis();
      if (!calSaved && millis() - goodSince > 3000) {
        calSaved = true;
        Serial.println(sh2_saveDcdNow() == SH2_OK ? "calibration saved to the sensor"
                                                  : "could not save calibration");
      }
    } else {
      goodSince = 0;
    }
    if (millis() - lastPrint >= 200) {
      lastPrint = millis();
      float r = value.un.rotationVector.real;
      float i = value.un.rotationVector.i;
      float j = value.un.rotationVector.j;
      float k = value.un.rotationVector.k;
      float pitch = asin(-2.0f * (i * k - j * r) / (i * i + j * j + k * k + r * r));
      float roll  = atan2(2.0f * (j * k + i * r), -i * i - j * j + k * k + r * r);
      // where the Y arrow points, in east/north
      float east  = 2.0f * (i * j - r * k);
      float north = 1.0f - 2.0f * (i * i + k * k);
      float heading = fmodf(atan2(east, north) * RAD_TO_DEG + 360.0f, 360.0f);
      Serial.printf("facing %-2s  heading %5.1f  pitch %6.1f  roll %6.1f  accuracy %u\n",
                    compassPoint(heading), heading,
                    pitch * RAD_TO_DEG, roll * RAD_TO_DEG,
                    value.status & 0x03);
    }
  }

  if (millis() - lastRate >= 5000) {
    lastRate = millis();
    Serial.printf("-- %lu readings in 5 s (expect ~100), %lu restarts so far\n",
                  (unsigned long)rateCount, (unsigned long)restarts);
    rateCount = 0;
  }

  if (millis() - lastEvent > 1000) {
    restarts++;
    Serial.printf("no data for 1 s (restart %lu): restarting the BNO085\n",
                  (unsigned long)restarts);
    ready = false;
    tryNow = true;
  }
}
