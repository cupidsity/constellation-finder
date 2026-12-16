# constellation-finder

A handheld, offline constellation finder. Pick a constellation on a round
touchscreen and the device tells you which way to turn and how far to tilt
until you're pointing at it. GPS gives location and time, a 9-axis IMU gives
the device's orientation, and everything runs on the device with no internet
connection.

Being built in two parts: electronics + software first, then a custom
3D-printed enclosure.

## status

- [x] parts chosen, power plan settled (2026-12-14)
- [ ] wiring + bench tests (I2C scan, GPS, IMU, touchscreen)
- [x] firmware: star database, coordinate math, guidance UI (first version, 2026-12-16)
- [ ] enclosure CAD + prints
- [ ] field test under the night sky

## hardware

| part | job |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-1.46 | brain, 412x412 round touchscreen, onboard LiPo charging |
| BNO085 9-DoF IMU | heading, tilt and orientation |
| HGLRC M100 Mini GPS | location and UTC time |
| 3.7V LiPo with MX1.25 2-pin plug | portable power |
| 3D-printed enclosure | housing (part 2) |

The original plan also had a 5V boost converter and a separate charging
module. Neither is needed: the GPS runs on 3.3V and the board charges the
battery itself. Details in [docs/hardware.md](docs/hardware.md).

## how it works (planned)

1. GPS gives latitude, longitude and UTC time.
2. Local sidereal time plus each star's right ascension and declination give
   its altitude and azimuth for this place and moment.
3. The BNO085 gives the device's heading (corrected for magnetic declination)
   and tilt.
4. The screen shows the difference: turn left or right, tilt up or down,
   until the device lines up with the constellation.

## docs

- [hardware](docs/hardware.md): parts, board pins, power plan
- [wiring](docs/wiring.md): what connects where
- [build log](docs/build-log.md): dated notes as the build goes
- [video plan](docs/video-plan.md): story and shot list for both parts

## repo layout

```
docs/       notes and wiring
firmware/   Arduino sketches (bench tests first, then the app)
cad/        enclosure files (part 2)
```
