// 02_imu
// Reads the BNO085's rotation vector (accelerometer + gyro + magnetometer,
// fused on the chip) and prints yaw (heading), pitch and roll in degrees,
// plus the accuracy status (0 = unreliable ... 3 = high).
// Prints a status line every 2 s until data flows, so the serial monitor
// always shows what's happening even if it connects late.
// Library: "Adafruit BNO08x" (Library Manager). The SparkFun library got
// stuck in a reset loop on this board, so this version uses Adafruit's.

#include <Wire.h>
#include <Adafruit_BNO08x.h>

#define PIN_SDA  11
#define PIN_SCL  10
#define BNO_RST  12
#define BNO_ADDR 0x4B

Adafruit_BNO08x bno(-1);   // we do the reset ourselves (the library waits too little)
sh2_SensorValue_t value;

bool ready = false;
uint32_t events = 0;
uint32_t resets = 0;
uint32_t stalls = 0;
uint32_t lastEvent = 0;
uint32_t lastStatus = 0;
uint32_t lastPrint = 0;

void setReports() {
  if (bno.enableReport(SH2_ROTATION_VECTOR, 50000)) {   // every 50 ms
    Serial.println("rotation vector on (every 50 ms)");
  } else {
    Serial.println("could not enable the rotation vector");
  }
}

void resetSensor() {
  pinMode(BNO_RST, OUTPUT);
  digitalWrite(BNO_RST, LOW);
  delay(10);
  digitalWrite(BNO_RST, HIGH);
  delay(300);   // the BNO085 needs a few hundred ms before it answers on I2C
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
}

void loop() {
  // Keep trying to start the sensor, reporting each attempt.
  if (!ready) {
    if (millis() - lastStatus >= 2000) {
      lastStatus = millis();
      Serial.println("starting BNO085 at 0x4B...");
      resetSensor();
      ready = bno.begin_I2C(BNO_ADDR, &Wire);
      Serial.println(ready ? "BNO085 ready" : "BNO085 begin failed");
      if (ready) {
        setReports();
        lastEvent = millis();
      }
    }
    return;
  }

  delay(10);

  if (bno.wasReset()) {
    resets++;
    Serial.printf("BNO085 was reset (%lu so far): turning reports back on\n",
                  (unsigned long)resets);
    setReports();
  }

  if (bno.getSensorEvent(&value) && value.sensorId == SH2_ROTATION_VECTOR) {
    events++;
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
                    value.status);
    }
  }

  // Watchdog: the BNO085 can freeze on the ESP32's I2C. If no data arrives
  // for 1 s, reset it and start over (the !ready branch above does that).
  if (millis() - lastEvent > 1000) {
    stalls++;
    Serial.printf("no data for 1 s (stall %lu): restarting the BNO085\n",
                  (unsigned long)stalls);
    ready = false;
    lastStatus = 0;
  }
}
