// 02_imu_uart
// Same test as 02_imu (yaw, pitch, roll + accuracy from the BNO085's rotation
// vector), but the sensor talks over UART instead of I2C.
//
// Why: over I2C the readings froze every few seconds. The BNO085 stretches
// the I2C clock in a way the ESP32-S3's I2C hardware doesn't handle, and
// Adafruit lists ESP32/ESP32-S3 as chips it doesn't work well with over I2C.
// UART doesn't have that problem.
//
// Wiring (unplug USB before soldering):
//   BNO085 PS1 -> 3V3     PS1 high + PS0 low = UART mode (read at reset)
//   BNO085 SDA -> GPIO1   in UART mode this is the sensor's TX
//   BNO085 SCL -> GPIO3   in UART mode this is the sensor's RX
//   BNO085 RST -> GPIO12  unchanged
//   VIN / GND unchanged. INT (GPIO13) isn't used here.
//   SDA/SCL come off the board's I2C pins (11/10), which keep running the
//   touchscreen, RTC and IO expander.
//
// Library: "Adafruit BNO08x". Its UART code waits forever when no bytes
// arrive, so this sketch checks the sensor is talking before handing over.
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled. Serial Monitor 115200.

#include <Adafruit_BNO08x.h>

#define BNO_RX   1         // ESP32 listens here (sensor SDA)
#define BNO_TX   3         // ESP32 talks here (sensor SCL)
#define BNO_RST  12
#define BNO_BAUD 3000000   // the BNO085's fixed UART speed

HardwareSerial IMU(2);     // UART1 is the GPS
Adafruit_BNO08x bno(-1);   // we do the reset ourselves (it needs ~300 ms)
sh2_SensorValue_t value;

bool ready = false;
bool driverOpen = false;   // the library allows one open session at a time
bool tryNow = true;
uint32_t restarts = 0;
uint32_t lastEvent = 0;
uint32_t lastTry = 0;
uint32_t lastPrint = 0;
uint32_t lastRate = 0;
uint32_t rateCount = 0;

void openPort() {
  // Pins are set here on purpose: if the library opened UART2 by itself,
  // the ESP32 core would put it on GPIO19/20, which are the USB pins.
  IMU.end();
  IMU.setRxBufferSize(2048);   // the sensor's startup message is ~300 bytes
  IMU.begin(BNO_BAUD, SERIAL_8N1, BNO_RX, BNO_TX);
}

void resetSensor() {
  pinMode(BNO_RST, OUTPUT);
  digitalWrite(BNO_RST, LOW);
  delay(10);
  digitalWrite(BNO_RST, HIGH);
  delay(300);
}

// True if the sensor sends anything: its startup message after the reset, or
// an answer to a soft reset (the same packet the library sends).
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

void enableReports() {
  if (bno.enableReport(SH2_ROTATION_VECTOR, 50000)) {   // every 50 ms
    Serial.println("rotation vector on (every 50 ms)");
  } else {
    Serial.println("could not enable the rotation vector");
  }
}

void startSensor() {
  Serial.println("starting BNO085 over UART...");
  if (driverOpen) {        // close the old session, or begin fails forever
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
  // Keep trying to start the sensor, every 2 s.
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

  // Only ask the library for data when bytes are waiting.
  if (IMU.available() && bno.getSensorEvent(&value) &&
      value.sensorId == SH2_ROTATION_VECTOR) {
    rateCount++;
    lastEvent = millis();
    if (millis() - lastPrint >= 200) {
      lastPrint = millis();
      float r = value.un.rotationVector.real;
      float i = value.un.rotationVector.i;
      float j = value.un.rotationVector.j;
      float k = value.un.rotationVector.k;
      float yaw   = atan2(2.0f * (i * j + k * r), i * i - j * j - k * k + r * r);
      float pitch = asin(-2.0f * (i * k - j * r) / (i * i + j * j + k * k + r * r));
      float roll  = atan2(2.0f * (j * k + i * r), -i * i - j * j + k * k + r * r);
      Serial.printf("yaw %7.1f  pitch %6.1f  roll %6.1f  accuracy %u\n",
                    yaw * RAD_TO_DEG, pitch * RAD_TO_DEG, roll * RAD_TO_DEG,
                    value.status & 0x03);
    }
  }

  // Every 5 s: how many readings arrived (20 per second expected = 100).
  if (millis() - lastRate >= 5000) {
    lastRate = millis();
    Serial.printf("-- %lu readings in 5 s (expect ~100), %lu restarts so far\n",
                  (unsigned long)rateCount, (unsigned long)restarts);
    rateCount = 0;
  }

  // Watchdog: no data for 1 s -> restart the sensor.
  if (millis() - lastEvent > 1000) {
    restarts++;
    Serial.printf("no data for 1 s (restart %lu): restarting the BNO085\n",
                  (unsigned long)restarts);
    ready = false;
    tryNow = true;
  }
}
