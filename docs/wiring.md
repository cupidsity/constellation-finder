# wiring

Both sensors run off the board's 3V3 pin. Nothing connects to 5V.

## BNO085 to the board header

| BNO085 | board header |
|---|---|
| VIN | 3V3 (shared with the GPS) |
| GND | GND |
| SDA | SDA (GPIO11) |
| SCL | SCL (GPIO10) |
| RST | 12 (GPIO12) |
| INT | 13 (GPIO13) |

- shares the I2C bus with the onboard touch, IMU and RTC, which already have
  pull-ups on the board
- INT is wired but currently unused: the Adafruit library polls instead.
- RST and INT are not strictly required, but wire them. Adafruit lists the
  BNO08x as unreliable over I2C with the ESP32 / ESP32-S3 (clock stretching),
  and the libraries use RST to recover the sensor and INT to read it only
  when it has data
- on an Adafruit breakout, leave P0/P1 unconnected: I2C is the default mode
- fallback if I2C stays flaky: the BNO085's UART mode on a free pin
  (GPIO1 or 3), no re-soldering needed if the full pin strip is on

## M100 Mini GPS to the board header

| GPS pad | board header |
|---|---|
| power (V / 5V) | 3V3 |
| ground (G) | GND |
| TX (T) | RXD (GPIO44) |
| RX (R) | TXD (GPIO43) |

- the data lines cross: GPS TX goes to the board's RX, GPS RX to the board's TX
- the GPS power pad may be labeled 5V, but it accepts 3.3-5V
- match wires by the labels printed on the GPS board, not by cable color
- TXD (GPIO43) carries the chip's boot messages for a moment at power-on.
  The GPS should ignore them; if it ever causes trouble, move the GPS to
  GPIO1/3 instead

## rules

1. the header has only **one 3V3 pin** and both sensors need it: run 3V3 and
   GND to a breadboard rail and power both sensors from there (or splice the
   two power wires into one jumper)
2. all grounds together (the header has three GND pins, use any)
3. wire and test on USB power first, add the battery last
4. check the LiPo plug polarity before plugging it in

## I2C devices (confirmed 2026-12-14 with `00_i2c_scan`)

| address | device |
|---|---|
| 0x20 | IO expander (onboard) |
| **0x4B** | **BNO085** |
| 0x51 | PCF85063 RTC (onboard) |
| 0x53 | SPD2010 touch (onboard) |
| 0x6B | QMI8658 IMU (onboard) |
| 0x7E | onboard (also answers) |

The BNO085 only answers once its RST pin is driven high: this breakout has no
pull-up on RST, so every sketch must set GPIO12 as an output and hold it high.

## pin constants for the firmware

```cpp
// I2C, shared with the onboard touch / IMU / RTC
#define PIN_SDA 11
#define PIN_SCL 10

// BNO085 control lines
#define BNO_RST 12
#define BNO_INT 13

// GPS on the header UART
#define GPS_RX   44   // board RX  <- GPS TX
#define GPS_TX   43   // board TX  -> GPS RX
#define GPS_BAUD 115200
```
