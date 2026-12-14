# build log

Newest first.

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
