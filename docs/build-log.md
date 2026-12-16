# build log

Newest first.

## 2026-12-16: the constellation finder works

- `firmware/finder`: hold the board up like a window and the screen shows the
  stars and constellation lines behind it. The one under the crosshair is named;
  the BOOT button picks a constellation above the horizon and an arrow guides
  you to it.
- Sky math: sidereal time from GPS time and longitude, so the sky turns with
  the Earth. Star data and stick figures from d3-celestial (BSD). Checked on a
  computer against textbook sidereal-time examples.
- True north: the compass reads magnetic north, so the World Magnetic Model
  2025 corrects it from the GPS position. Checked against NOAA's official test
  values.
- After the first GPS fix the board saves its location and sets the onboard
  clock (PCF85063), so it starts instantly indoors next time.
- Battery: unplugging USB turned the board off. GPIO7 is a power latch the
  firmware has to hold high. Fixed, plus battery voltage on GPIO8 (3:1 divider,
  4.15 V on USB with a nearly full cell), a charging guess from the voltage
  trend, and a 2 s hold on the power button (GPIO6) to turn off.
- Redesign: a "magical compact" look. Raspberry-plum sky, pearl rim with a
  heart clasp, sparkle stars, a heart crosshair, ribbon names in Mochiy Pop One,
  Cupid's arrow for find mode, and a sparkle bloom when a constellation is found.
  `tools/ui_preview.cpp` renders the screen on a computer before uploading.
- The Arduino IDE froze once and later lost track of the USB port while macOS
  still saw it. Quitting and reopening fixed the freeze.

## 2026-12-16: compass calibrated, first graphics on the screen

- Accuracy kept falling back to 0. Three separate causes:
  - every upload or board restart reset the sensor's calibration. Fix: the
    sketch now saves it to the sensor (`sh2_saveDcdNow()`) once accuracy has
    been 3 for 3 seconds
  - the sensor dangled on its wires next to the board's speaker magnet and
    the laptop. Fix: tape it to the board so they move together, and test
    away from the laptop
  - it was lying upside down, which flips the Euler yaw by 180 degrees. Fix:
    the heading now comes straight from the quaternion (where the Y axis
    points), so it's right at any tilt
- Result: accuracy 3, and pointing the Y arrow north reads N, matching a
  phone compass.
- `03_compass`: first graphics. A dial with N/E/S/W that turns with the
  sensor, a fixed pink pointer, the heading in big numbers, tilt, and three
  calibration dots. Arduino_GFX ("GFX Library for Arduino" 1.7.0) has an
  SPD2010 driver; the whole frame is drawn in a PSRAM canvas and pushed over
  QSPI about 25 times a second. Fonts are FreeSans from Arduino_GFX's font
  pack.
- Next: point the device at the sky and have it name the constellation, and
  guide you to one you pick.

## 2026-12-14: BNO085 steady over UART

- Rewired: PS1 to 3V3, sensor SDA to GPIO1, sensor SCL to GPIO3.
- `02_imu_uart`: all 100 readings arrive every 5 s, 0 restarts, and yaw,
  pitch and roll follow the sensor as it moves. Over I2C it never lasted more
  than a few seconds.
- Accuracy still 0: the compass needs its figure-8 calibration next.

## 2026-12-14: BNO085 freezes over I2C, switching to UART

- With the sensor moving, readings stopped after a few seconds every time
  (yaw changed, then nothing). A 1 s watchdog that restarted the sensor never
  got it back: `begin` failed over and over.
- Not the wiring: a fresh I2C scan right after still finds it at 0x4B.
- Two causes:
  - the BNO085 stretches the I2C clock in a way the ESP32-S3's I2C hardware
    doesn't handle. Adafruit lists ESP32 and ESP32-S3 as chips it doesn't work
    well with over I2C, and suggests UART or SPI instead.
  - the restart was broken too: the Adafruit library keeps one session open,
    so `begin` can't succeed again until `sh2_close()` is called.
- Fix: UART mode. PS1 to 3V3, sensor SDA to GPIO1, sensor SCL to GPIO3, RST
  stays on GPIO12. That also takes the BNO085 off the board's I2C bus, so a
  stuck sensor can't take the touchscreen and RTC down with it.
- New sketch `02_imu_uart`: opens UART2 on GPIO1/3 at 3 Mbaud (pins set by
  hand, because the core's default pins for UART2 on the S3 are the USB pins),
  checks the sensor is sending before starting the library, closes the old
  session before a restart, and prints readings per 5 s.

## 2026-12-14: BNO085 orientation data flowing

- SparkFun BNO08x library: sensor starts, then loops on "could not enable the
  rotation vector" / "was reset". 400 kHz I2C made it worse (begin failed),
  polling without INT didn't start at all.
- Adafruit BNO08x library: "I2C address not found" at first. The I2C scan still
  saw the sensor, so the hardware was fine: the library's reset only waits
  ~10 ms, and the BNO085 needs a few hundred ms to boot. Fix: reset it
  ourselves with a 300 ms wait, then `begin_I2C(0x4B)`.
- Result: rotation vector at 20 Hz. First reading on the bench: yaw 78.6,
  pitch -1.4, roll -76.0 (breakout standing on its edge), accuracy 0
  (compass not calibrated yet).
- Next: move the sensor to check yaw/pitch/roll respond, and do the figure-8
  calibration until accuracy reaches 2-3.

## 2026-12-14: first bench tests pass

- The Mac didn't see the board over USB at first, even in download mode, while
  the screen still lit up. Suspected a solder bridge between the header's USB
  data pins (DP/DN) and SDA/SCL right across from them. After checking the
  header joints it showed up as `/dev/cu.usbmodem1101`.
- Installed the esp32 core (3.3.12) in the Arduino IDE.
- `00_i2c_scan`: BNO085 missing on the first run. Its RST pin floats low on this
  breakout, so it sat in reset. After driving GPIO12 high it answers at
  **0x4B**, next to the onboard chips (0x20, 0x51, 0x53, 0x6B, 0x7E).
- `01_gps_raw`: NMEA text at 115200 and a 3D fix with 7 satellites, running
  from 3V3. So no boost converter is needed, and TinyGPSPlus can parse it.
- Next: `02_imu` (BNO085 heading and pitch), then GPS time + position parsing.

## 2026-12-14: soldering plan

- GPS: 4 wires (power, GND, TX, RX), soldered to female jumpers that plug onto
  the board header. Nothing soldered to the ESP32 board itself.
- BNO085: full pin strip soldered on; 6 wires used (VIN, GND, SDA, SCL, RST,
  INT). RST -> GPIO12, INT -> GPIO13.
- Why RST/INT: the BNO08x is known to be flaky over I2C on the ESP32-S3; the
  libraries use RST to recover it and INT to read only when data is ready.
- The header has one 3V3 pin for two sensors: power both from a breadboard
  rail.
- The board's header is 1.27 mm pitch, so regular jumper wires don't fit.
  Options: 1.27 mm female jumpers / ribbon cable, or careful direct soldering
  with thin wire.

## 2026-12-14: GPS powers on from 3V3

- The M100 Mini's power pad is labeled 5V, but retailers list 3.3-5V input.
  Wired it to the board's 3V3 pin and the power LED comes on.
- 3V3 is the better choice if it holds up: it's powered on USB and on battery,
  so the GPS keeps working when the device goes portable.
- Fallback if it never gets a fix on 3V3: move the power wire to the header's
  5V pin (USB only, so a boost converter would come back for battery use).
- Added the first bench-test sketches: `00_i2c_scan` and `01_gps_raw`.

## 2026-12-14: parts and power plan

- Main board confirmed: Waveshare ESP32-S3-Touch-LCD-1.46 (round 412x412
  touchscreen). Sensors: BNO085 IMU and HGLRC M100 Mini GPS.
- Settled the open questions from the plan:
  - GPS runs on 3.3V, so no 5V boost converter
  - the board charges the LiPo itself (MX1.25 header), so no charging module
  - GPS goes on the header UART (RXD/TXD), BNO085 on the shared I2C bus
- Things to remember:
  - GPIO14/16/17 on the header are shared with the TF card
  - the onboard speaker has a magnet: keep the BNO085 away from it in the
    enclosure
  - the onboard QMI8658 has no magnetometer, which is why the BNO085 is needed
- Next:
  1. film the parts flat-lay and concept sketches before anything is soldered
  2. wire both sensors on USB power ([wiring](wiring.md))
  3. bench tests: I2C scan, GPS raw output, IMU heading
