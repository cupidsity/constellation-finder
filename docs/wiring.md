# wiring

Both sensors run off the board's 3V3 pin. Nothing connects to 5V.

## BNO085 to the board header

| BNO085 | board header |
|---|---|
| VIN | 3V3 |
| GND | GND |
| SDA | SDA (GPIO11) |
| SCL | SCL (GPIO10) |

- shares the I2C bus with the onboard touch, IMU and RTC, which already have
  pull-ups on the board
- on an Adafruit breakout, leave P0/P1 unconnected: I2C is the default mode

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
  GPIO12/13 instead

## rules

1. all grounds together (the header has three GND pins, use any)
2. wire and test on USB power first, add the battery last
3. check the LiPo plug polarity before plugging it in

## I2C devices we expect to see

Confirm with the `00_i2c_scan` sketch and replace this table with the real
results.

| address | device |
|---|---|
| 0x4A or 0x4B | BNO085 |
| 0x51 | PCF85063 RTC (onboard) |
| others | onboard touch controller, QMI8658 IMU, IO expander |

## pin constants for the firmware

```cpp
// I2C, shared with the onboard touch / IMU / RTC
#define PIN_SDA 11
#define PIN_SCL 10

// GPS on the header UART
#define GPS_RX   44   // board RX  <- GPS TX
#define GPS_TX   43   // board TX  -> GPS RX
#define GPS_BAUD 115200
```
