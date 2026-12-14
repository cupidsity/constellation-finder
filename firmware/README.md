# firmware

Arduino sketches for the ESP32-S3 (Arduino IDE + the esp32 core by
Espressif). Bench-test one part at a time, then build the app.

| sketch | checks |
|---|---|
| `00_i2c_scan` | every I2C device answers, including the BNO085 |
| `01_gps_raw` | GPS data arrives at 115200 baud; then a fix and UTC time |
| `02_imu` | BNO085 rotation vector gives heading and pitch |
| `03_display` | touchscreen draws and reads touches (start from Waveshare's demo) |
| `app/` | the constellation finder itself |

Pin numbers are in [../docs/wiring.md](../docs/wiring.md).
