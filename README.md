# constellation-finder

A handheld, offline constellation finder. Hold it up and the round screen
shows the stars behind it and names the constellation in the middle. Or pick a
constellation and an arrow tells you which way to turn until you're pointing
at it. GPS gives location and time, a 9-axis IMU gives the device's
orientation, and everything runs on the device with no internet connection.

Built in two parts: electronics + software first, then a custom 3D-printed
enclosure shaped like a fossil star.

## hardware

| part | job |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-1.46 | brain, 412x412 round touchscreen, onboard LiPo charging |
| BNO085 9-DoF IMU | heading, tilt and orientation |
| HGLRC M100 Mini GPS | location and UTC time |
| 3.7V LiPo with MX1.25 2-pin plug | portable power |
| 3D-printed enclosure | housing (part 2) |

How the parts connect:

```mermaid
flowchart LR
    USB["USB-C<br/>charging + code upload"]
    BAT["3.7V LiPo battery<br/>MX1.25 plug"]
    GPS["M100 Mini GPS<br/>location + time"]
    IMU["BNO085 motion sensor<br/>compass + gyro + tilt"]

    subgraph BOARD["Waveshare ESP32-S3-Touch-LCD-1.46"]
        direction TB
        MCU["ESP32-S3<br/>star map + sky math"]
        LCD["Round touchscreen<br/>412 x 412"]
        RTC["Clock chip<br/>PCF85063"]
        PWR["Charger, power button<br/>and battery gauge"]
        MCU -->|QSPI| LCD
        MCU <-->|I2C| RTC
        PWR --> MCU
    end

    USB --> PWR
    BAT <--> PWR
    GPS -->|"UART 115200<br/>TX to GPIO44, RX to GPIO43"| MCU
    IMU -->|"UART 3 Mbaud<br/>SDA to GPIO1, SCL to GPIO3<br/>RST on GPIO12, PS1 to 3V3"| MCU
    BOARD -.->|"3V3 + GND"| GPS
    BOARD -.->|"3V3 + GND"| IMU
```

Pin-by-pin wiring (more in [docs/wiring.md](docs/wiring.md)):

![wiring schematic](docs/img/wiring-schematic.png)

## how it works

The finder answers three questions, then looks up the answer in a star map
stored on the board.

1. **Where are you?** GPS gives the spot on Earth, which decides what part of
   the sky is overhead.
2. **What time is it?** The sky turns about 15 degrees an hour, so the clock
   (set by GPS, kept by the onboard clock chip) says how far it has turned.
3. **Which way are you pointing?** The BNO085 combines a compass, a gyroscope
   and a tilt sensor to give the direction the back of the device is aimed,
   corrected to true north.

From those it works out which patch of sky is behind the screen and draws it,
using a built-in catalog of about 1,600 stars and 88 constellations. The
screen acts like a window onto the sky behind it.

- **Identify:** the constellation nearest the center is highlighted and named.
- **Find:** pick a constellation and an arrow shows which way to turn until
  it is centered.

There is no camera and no internet, so it works indoors, through clouds and
in daylight.

## data and credits

- **Stars and constellations:** [d3-celestial](https://github.com/ofrohn/d3-celestial)
  by Olaf Frohn (BSD-3-Clause). `tools/make_sky_data.py` converts its data files
  into `firmware/finder/sky_data.h`: about 1,600 stars down to magnitude 5, the
  88 constellations and their stick figures. Star positions come from the
  Hipparcos catalogue; the constellation lines follow the IAU.
- **True north:** World Magnetic Model 2025 from NOAA NCEI and the British
  Geological Survey (public domain).
- **Fonts:** Mochiy Pop One and M PLUS Rounded 1c (SIL Open Font License 1.1).
- **Touchscreen:** the SPD2010 commands follow Espressif's
  `esp_lcd_touch_spd2010` driver (Apache-2.0).

Full license texts are in [firmware/finder/DATA_LICENSE.md](firmware/finder/DATA_LICENSE.md)
and [FONT_LICENSE.txt](firmware/finder/FONT_LICENSE.txt).

## docs

- [hardware](docs/hardware.md): parts, board pins, power plan
- [wiring](docs/wiring.md): what connects where

## repo layout

```
docs/       notes, wiring and diagrams
firmware/   Arduino sketches (bench tests first, then the app in finder/)
tools/      desktop checks and the scripts that build the star data and fonts
3d-model/   enclosure files to print (enclosure/)
cad/        enclosure requirements and notes
```
