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

### 20-pin header

| label | GPIO | notes |
|---|---|---|
| 13 | GPIO13 | free |
| 12 | GPIO12 | free |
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
| 3 | GPIO3 | free (strapping pin: don't hold it high/low at boot) |
| 1 | GPIO1 | free |
| 0 | GPIO0 | BOOT button, avoid |
| DP | GPIO20 | USB D+, leave alone (flashing + serial) |
| DN | GPIO19 | USB D-, leave alone |
| GND | - | ground |
| 5V | - | USB 5V |

Free after our wiring: GPIO1, 3, 12, 13 (and 14/16/17 if the TF card
isn't used).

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
- I2C address 0x4A or 0x4B depending on the breakout (Adafruit defaults to
  0x4A); confirm with the I2C scan
- runs on 3.3V
- why it's needed: the board's own QMI8658 is accelerometer + gyroscope only.
  Without a magnetometer there's no compass heading, and heading is what tells
  you which way to turn.

## HGLRC M100 Mini GPS

- u-blox M10 chip, ceramic antenna, 15x15x5.2 mm
- input 3.3-5V
- 115200 baud, u-blox (UBX) output protocol, up to 10 Hz
- 4-pin SH1.0 cable included; power and PPS LEDs on the board
- if it only sends UBX (not NMEA text), parse it with the SparkFun u-blox
  GNSS library instead of an NMEA-only parser. Check in the GPS bench test.

## power plan

These were the open questions in the original plan:

| question | answer |
|---|---|
| enough free GPIO? | yes. GPS on the header UART, BNO085 on the shared I2C bus, four pins still free |
| battery charging? | built in, through the MX1.25 BAT header. No separate charging module |
| 5V for the GPS? | not needed. The M100 Mini takes 3.3-5V, so it runs from 3V3, which works on USB and on battery. No boost converter |

Battery: single-cell 3.7V LiPo with an MX1.25 2-pin plug.
**Check the plug's polarity against the board's markings before connecting.**
LiPo plugs with reversed wiring are common and can damage the board.

## notes for the enclosure (part 2)

- keep the BNO085 away from the onboard speaker's magnet and from the battery
  leads: both throw off the compass heading
- GPS antenna facing up with nothing metal above it
- keep the USB-C port reachable for charging and flashing
