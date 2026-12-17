# wiring

The GPS is powered from the header's 5V pin and the BNO085 from the 3V3 pin.

![wiring schematic](img/wiring-schematic.png)

The block diagram source is in [hardware.mmd](hardware.mmd).

## BNO085 to the board header

The BNO085 runs in **UART mode** (since 2026-12-14). Over I2C it froze every
few seconds on the ESP32-S3.

| BNO085 | board header | job in UART mode |
|---|---|---|
| VIN | 3V3 | power |
| GND | GND | ground |
| PS1 | 3V3 | PS1 high + PS0 low selects UART |
| SDA | 1 (GPIO1) | sensor TX, board receives |
| SCL | 3 (GPIO3) | sensor RX, board sends |
| RST | 12 (GPIO12) | reset, driven by the firmware |
| INT | 13 (GPIO13) | wired, unused in UART mode |

- leave PS0 low (it's pulled low on the breakout)
- the mode pins are read at reset, so the firmware's RST pulse picks up the
  mode even without a power cycle
- the sensor is no longer on the board's I2C bus, so a stuck sensor can't
  block the touchscreen, RTC or IO expander
- UART speed is fixed at 3,000,000 baud

## M100 Mini GPS to the board header

| GPS pad | board header |
|---|---|
| power (V / 5V) | 5V |
| ground (G) | GND |
| TX (T) | RXD (GPIO44) |
| RX (R) | TXD (GPIO43) |

- the data lines cross: GPS TX goes to the board's RX, GPS RX to the board's TX
- the GPS's listed input range is 3.3-5V. On the 5V pin it powers up and gets
  a fix on battery too (USB unplugged)
- the M100's lights: blue = power, red = fix. The red light flickers once it
  has a position
- if the screen says "no data from the GPS" while the red light flickers, the
  T wire isn't making contact. The 1.27 mm header pins are small, so solder the
  joint or use a jumper that grips the pin firmly
- match wires by the labels printed on the GPS board, not by cable color
- TXD (GPIO43) carries the chip's boot messages for a moment at power-on.
  The GPS should ignore them; if it ever causes trouble, move the GPS to
  GPIO1/3 instead

## rules

1. GPS power goes to the 5V pin, BNO085 power (VIN and PS1) to the 3V3 pin
2. all grounds together (the header has three GND pins, use any)
3. wire and test on USB power first, add the battery last
4. check the LiPo plug polarity before plugging it in

## I2C devices (confirmed 2026-12-14 with `00_i2c_scan`)

| address | device |
|---|---|
| 0x20 | IO expander (onboard) |
| 0x4B | BNO085 (only while it was on I2C; it's on UART now) |
| 0x51 | PCF85063 RTC (onboard) |
| 0x53 | SPD2010 touch (onboard) |
| 0x6B | QMI8658 IMU (onboard) |
| 0x7E | onboard (also answers) |

The BNO085 only runs once its RST pin is driven high: this breakout has no
pull-up on RST, so every sketch must set GPIO12 as an output and hold it high.

## pin constants for the firmware

```cpp
// I2C, onboard touch / IMU / RTC / IO expander
#define PIN_SDA 11
#define PIN_SCL 10

// BNO085 on UART2 (HardwareSerial IMU(2))
#define BNO_RX   1         // board RX <- sensor SDA (its TX)
#define BNO_TX   3         // board TX -> sensor SCL (its RX)
#define BNO_RST  12
#define BNO_INT  13        // wired, unused in UART mode
#define BNO_BAUD 3000000

// GPS on the header UART
#define GPS_RX   44   // board RX  <- GPS TX
#define GPS_TX   43   // board TX  -> GPS RX
#define GPS_BAUD 115200
```
