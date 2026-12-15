# firmware

Arduino sketches for the ESP32-S3 (Arduino IDE + the esp32 core by
Espressif). Bench-test one part at a time, then build the app.

| sketch | checks | status |
|---|---|---|
| `00_i2c_scan` | every I2C device answers, including the BNO085 | passed: BNO085 at 0x4B |
| `01_gps_raw` | GPS data arrives at 115200 baud; then a fix and UTC time | passed: NMEA, 3D fix, 7 satellites |
| `02_imu` | BNO085 rotation vector gives heading and pitch | data flowing (Adafruit BNO08x library); movement + calibration check next |
| `03_display` | touchscreen draws and reads touches (start from Waveshare's demo) | |
| `app/` | the constellation finder itself | |

Pin numbers are in [../docs/wiring.md](../docs/wiring.md).

## running a sketch

1. Open the `.ino` file in the Arduino IDE (esp32 core 3.3.12 installed).
2. Tools > Board: **ESP32S3 Dev Module** (the port shows up as
   `/dev/cu.usbmodem…`).
3. Tools > USB CDC On Boot: **Enabled** (so the serial monitor works over the
   USB-C cable).
4. Pick the board's port, then Upload.
5. Open the Serial Monitor at **115200** baud.

If the upload won't start: hold BOOT, tap RESET (or replug USB), release BOOT,
then upload again.
