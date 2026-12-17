# firmware

Arduino sketches for the ESP32-S3 (Arduino IDE + the esp32 core by
Espressif). Bench-test one part at a time, then build the app.

| sketch | checks | status |
|---|---|---|
| `00_i2c_scan` | every I2C device answers, including the BNO085 | passed: BNO085 at 0x4B |
| `01_gps_raw` | GPS data arrives at 115200 baud; then a fix and UTC time | passed: NMEA, 3D fix, 7 satellites |
| `02_imu` | BNO085 rotation vector over I2C | works for a few seconds, then freezes (BNO085 I2C + ESP32-S3 problem); kept for reference |
| `02_imu_uart` | same test with the BNO085 in UART mode | passed: 100 readings per 5 s, 0 restarts, accuracy 3 after a figure-8, heading matches a phone compass. Saves its calibration to the sensor |
| `03_compass` | live compass on the round screen: turning dial, heading, tilt, calibration dots | passed. Needs Tools > PSRAM: **OPI PSRAM** and the "GFX Library for Arduino" (1.7.0) |
| `finder` | the constellation finder: the screen shows the sky behind the device, names the constellation under the heart, Cupid's arrow guides you to one you pick with BOOT. GPS time and place, true north, battery and power button | working on the bench. Outdoor star check next. Needs OPI PSRAM and the GFX Library for Arduino |

Pin numbers are in [../docs/wiring.md](../docs/wiring.md).

## reading the finder's screen

- **three hearts at the top**: compass calibration, 0 to 3. Three mint hearts
  means the pointing can be trusted. Fewer: move the device in a figure-8,
  away from metal and magnets
- **"GPS" or "saved spot"**: whether the place comes from a live fix or the
  last one saved
- **dotted line with N, E, S, W**: the horizon. Stars below it are hidden by
  the ground right now
- **heart in the middle**: the constellation nearest to it is highlighted and
  named on the ribbon
- **arrow**: after picking a constellation with BOOT, turn the way it points
- **bottom line**: where the device is pointing (compass direction and degrees
  up)
- hold the power button for 2 seconds, then let go, to switch off

Desktop checks in `../tools/` (no board needed):
- `sky_test.cpp`: sidereal time, star positions, screen projection, NMEA parsing
- `battery_test.cpp`: battery percent and the charging guess
- `ui_preview.cpp`: draws the finder's screen to image files for a sample sky
- `make_sky_data.py` / `make_gfx_font.py`: rebuild the star data and fonts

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
