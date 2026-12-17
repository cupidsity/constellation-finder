# hardware

## main board: Waveshare ESP32-S3-Touch-LCD-1.46

- ESP32-S3R8, dual core up to 240 MHz (Wi-Fi and BLE are there but unused:
  the device is offline)
- 1.46" round IPS, 412x412, SPD2010 display + touch controller
  (QSPI display, I2C touch)
- onboard: QMI8658 6-axis IMU, PCF85063 RTC, PCM5101 audio + speaker,
  microphone, TF card slot
- MX1.25 2-pin LiPo header with charging and discharging; the charge LED
  stays on while charging and goes off when full
- separate header for a rechargeable RTC backup battery
- docs: https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.46
- display driver: "GFX Library for Arduino" (1.7.0), `Arduino_SPD2010` over
  QSPI: CS 21, SCK 40, D0 46, D1 45, D2 42, D3 41. Backlight on GPIO5 (high =
  on). The LCD reset sits on the IO expander and isn't needed at boot
- battery and power (pins from the schematic notes in a community project for
  this board, confirmed by readings):
  - **GPIO7 power latch**: drive it high at boot, or the board switches off as
    soon as USB is unplugged. Driving it low turns the board off on battery
  - **GPIO6 power button** (low when pressed)
  - **GPIO8 battery voltage** through a 3:1 divider
  - the charge status only drives the charge LED; no GPIO reads it
- a full-screen canvas is 412x412x2 bytes = 330 KB, so it lives in PSRAM:
  Tools > PSRAM must be **OPI PSRAM** or `begin()` fails

### 20-pin header

1.27 mm pitch, half the spacing of normal 2.54 mm jumper wires. Standard
Dupont jumpers don't fit: use 1.27 mm female jumpers / a 2x10 1.27 mm ribbon
cable, or solder thin (28-30 AWG) wire straight to the pins.

| label | GPIO | notes |
|---|---|---|
| 13 | GPIO13 | **BNO085 INT** |
| 12 | GPIO12 | **BNO085 RST** |
| RXD | GPIO44 | UART0 RX, **GPS TX goes here** |
| TXD | GPIO43 | UART0 TX, **GPS RX goes here** |
| GND | - | ground |
| 3V3 | - | 3.3V out, **powers both sensors** |
| SDA | GPIO11 | I2C data, shared with onboard touch, IMU, RTC. Not a regular GPIO |
| SCL | GPIO10 | I2C clock, shared. Not a regular GPIO |
| GND | - | ground |
| BAT | - | battery + |
| 17 | GPIO17 | also TF card MOSI |
| 16 | GPIO16 | also TF card MISO |
| 14 | GPIO14 | also TF card SCLK |
| 3 | GPIO3 | **BNO085 SCL** (board TX in UART mode). Strapping pin, fine as an output |
| 1 | GPIO1 | **BNO085 SDA** (board RX in UART mode) |
| 0 | GPIO0 | BOOT button, avoid |
| DP | GPIO20 | USB D+, leave alone (flashing + serial) |
| DN | GPIO19 | USB D-, leave alone |
| GND | - | ground |
| 5V | - | USB 5V only (dead on battery), unused |

Free after our wiring: 14/16/17, only if the TF card isn't used.

### pins used inside the board (don't reuse)

- LCD: GPIO40 (SCK), 41/42/45/46 (data), 21 (CS), 18 (TE), 5 (backlight)
- touch interrupt: GPIO4
- RTC interrupt: GPIO9
- TF card: GPIO14, 16, 17
- mic: GPIO2, 15, 39
- speaker: GPIO38, 47, 48
- reset/interrupt lines for LCD, touch, IMU and TF card go through an IO
  expander (EXIO1-5), not direct GPIOs

## BNO085 9-DoF IMU

- accelerometer + gyroscope + **magnetometer**, with sensor fusion on the chip
- rotation vector output gives heading and tilt directly
- runs in **UART mode** (PS1 high) on GPIO1/3 at 3 Mbaud: steady 20 readings
  per second with no restarts. See [wiring](wiring.md)
- over I2C (address 0x4B on this breakout) it froze after a few seconds every
  time. Adafruit lists the BNO08x as not working well over I2C with the
  ESP32 / ESP32-S3 (clock stretching)
- RST has no pull-up on this breakout: firmware must drive GPIO12 high or the
  sensor stays in reset
- after a reset it needs ~300 ms to boot. The Adafruit library's own reset
  only waits ~10 ms, so we reset it ourselves (`Adafruit_BNO08x bno(-1)` plus
  a manual RST pulse and 300 ms wait)
- library: **Adafruit BNO08x**. Gotchas found so far:
  - its UART read waits forever when no bytes arrive: only call
    `getSensorEvent()` when `IMU.available()`, and check the sensor is sending
    before `begin_UART()`
  - it keeps one session open: call `sh2_close()` before starting it again
  - open UART2 with explicit pins before `begin_UART()`. The library calls
    `begin(3000000)` without pins, and the core's default UART2 pins on the
    S3 are GPIO19/20, the USB pins
- the SparkFun BNO08x library started the sensor but then got stuck in a
  "could not enable report / was reset" loop (over I2C)
- runs on 3.3V
- heading: the default frame is X = east, Y = north, Z = up. The firmware
  takes the heading of the Y axis straight from the quaternion
  (east = 2(ij - rk), north = 1 - 2(i^2 + k^2), heading = atan2(east, north)),
  which stays right when the sensor is tilted or upside down. The Euler yaw
  flips by 180 degrees upside down. Only trustworthy once accuracy reaches
  2-3 (figure-8 calibration)
- calibrate with the sensor fixed to the board: the board's speaker magnet
  moves with it in the finished device, so calibration only cancels it out
  if they move together. Keep laptops and other metal away while testing
- why it's needed: the board's own QMI8658 is accelerometer + gyroscope only.
  Without a magnetometer there's no compass heading, and heading is what tells
  you which way to turn.

## HGLRC M100 Mini GPS

- u-blox M10 chip, ceramic antenna, 15x15x5.2 mm
- input 3.3-5V
- 115200 baud, u-blox (UBX) output protocol, up to 10 Hz
- 4-pin SH1.0 cable included; power and PPS LEDs on the board
- confirmed: it sends standard NMEA text ($GNGGA, $GNRMC, ...) at 115200, so
  a normal NMEA parser like TinyGPSPlus works
- confirmed: 3D fix with 7 satellites on the bench, powered from the 5V pin on
  USB. It has not been run from 3V3 yet
- powered from 3V3. On the header's 5V pin it lost power whenever USB was
  unplugged, because that pin is USB power only

## power plan

These were the open questions in the original plan:

| question | answer |
|---|---|
| enough free GPIO? | yes. GPS on the header UART (43/44), BNO085 on UART2 (GPIO1/3) plus GPIO12/13. 14/16/17 stay free if the TF card isn't used |
| battery charging? | built in, through the MX1.25 BAT header. No separate charging module |
| 5V for the GPS? | not needed. The M100 Mini takes 3.3-5V, so it runs from 3V3, which works on USB and on battery. The header's 5V pin is USB only. No boost converter |

Battery: single-cell 3.7V LiPo with an MX1.25 2-pin plug.
**Check the plug's polarity against the board's markings before connecting.**
LiPo plugs with reversed wiring are common and can damage the board.

## enclosure (part 2)

A fossil star, about 129 x 120 x 55 mm, printed as two halves. Files are in
`3d-model/enclosure/`.

| part | what it does |
|---|---|
| `star-front` | screen window ringed by thorns, a ledge for the glass, a round pocket for the board, USB-C slot at the bottom |
| `star-back` | space for the sensors and battery, three posts that hold the ring in, raised ridges on the back |
| `pegs-x5` | five 5 mm pegs, one in each star point, join the halves |
| `screen-retainer-ring` | C-shaped ring that presses in behind the board so the screen can't slide back |

- print both halves with the flat joining face on the bed. The back half needs
  tree supports inside the hollow
- no magnets in the closure: they would sit next to the BNO085 and throw off
  the compass
- redo the figure-8 calibration once everything is inside. The sensor has to
  be fixed in place, and the battery and wiring sit closer to it there
- keep the BNO085 away from the onboard speaker's magnet and the battery leads
- GPS antenna facing the sky side with nothing metal above it

Not checked on a print yet:

- the board pocket is 42.8 mm across; the board's real diameter still needs
  measuring
- the ring is 3.5 mm tall, which assumes the screen plus board is 11.3 mm
  thick including the glass
- there is no hole for the power button yet
