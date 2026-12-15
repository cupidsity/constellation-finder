// 01_gps_raw
// Prints whatever the M100 Mini sends.
// Readable lines starting with '$' are NMEA text (e.g. $GNRMC, $GNGGA).
// Anything shown as <XX> hex is binary UBX data.
// Either way, data arriving means the wiring is right.

#define GPS_RX   44   // board RXD  <- GPS TX
#define GPS_TX   43   // board TXD  -> GPS RX
#define GPS_BAUD 115200

HardwareSerial GPS(1);

uint32_t bytesThisWindow = 0;
uint32_t windowStart = 0;

void setup() {
  Serial.begin(115200);
  delay(1500);  // give the USB serial monitor time to connect
  GPS.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("\nGPS raw output (RX=44, TX=43, 115200 baud)");
}

void loop() {
  while (GPS.available()) {
    uint8_t c = GPS.read();
    bytesThisWindow++;
    if (c == '\n' || c == '\r' || (c >= 32 && c < 127)) {
      Serial.write(c);
    } else {
      Serial.printf("<%02X>", c);
    }
  }

  if (millis() - windowStart > 5000) {
    if (bytesThisWindow == 0) {
      Serial.println("[no GPS data in 5 s: check GPS TX -> RXD, GPS RX -> TXD, and power]");
    }
    bytesThisWindow = 0;
    windowStart = millis();
  }
}
