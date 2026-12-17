#pragma once
#include <Wire.h>

// SPD2010 touch controller on the shared I2C bus. Command and register values
// follow Espressif's esp_lcd_touch_spd2010 driver (Apache-2.0).
class Spd2010Touch {
 public:
  bool touching = false;
  bool answered = false;
  int x = 0, y = 0;

  // presses and releases since the caller last emptied the queue, in order
  struct Event {
    bool press;
    uint32_t at;
  };
  Event events[8];
  int eventCount = 0;

  void begin(TwoWire *w) { wire = w; }

  void poll(uint32_t nowMs) {
    uint8_t st[4];
    if (!readReg(0x2000, st, 4)) {
      setTouching(false, nowMs);
      return;
    }
    answered = true;
    bool pointReady = st[0] & 0x01, gesture = st[0] & 0x02, aux = st[0] & 0x08;
    bool inBios = st[1] & 0x40, inCpu = st[1] & 0x20, cpuRun = st[1] & 0x08;
    uint16_t len = st[3] << 8 | st[2];

    if (inBios) {
      clearInt();
      command(0x04, 0x00, 0x01, 0x00);  // start the touch CPU
    } else if (inCpu) {
      command(0x50, 0x00, 0x00, 0x00);  // point mode
      command(0x46, 0x00, 0x00, 0x00);  // start scanning
      clearInt();
    } else if (cpuRun && len == 0) {
      clearInt();
    } else if (pointReady || gesture) {
      readPoints(len, pointReady, nowMs);
      for (int n = 0; n < 4; n++) {
        uint8_t hs[8];
        if (!readReg(0xFC02, hs, 8)) break;
        if (hs[5] == 0x82) {
          clearInt();
          break;
        }
        uint16_t next = hs[2] | hs[3] << 8;
        if (hs[5] != 0x00 || next == 0 || next > sizeof(buf)) break;
        readReg(0x0003, buf, next);
      }
    } else if (cpuRun && aux) {
      clearInt();
    }
    if (touching && nowMs - lastPointMs > 250) setTouching(false, nowMs);
  }

 private:
  TwoWire *wire = nullptr;
  uint8_t buf[64];
  uint32_t lastPointMs = 0;

  void command(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
    wire->beginTransmission(0x53);
    wire->write(a);
    wire->write(b);
    wire->write(c);
    wire->write(d);
    wire->endTransmission();
    delayMicroseconds(200);
  }

  void clearInt() { command(0x02, 0x00, 0x01, 0x00); }

  void setTouching(bool now, uint32_t ms) {
    if (now != touching && eventCount < 8) events[eventCount++] = {now, ms};
    touching = now;
  }

  bool readReg(uint16_t reg, uint8_t *out, int n) {
    wire->beginTransmission(0x53);
    wire->write(reg >> 8);
    wire->write(reg & 0xFF);
    if (wire->endTransmission() != 0) return false;
    delayMicroseconds(200);
    if (wire->requestFrom((uint8_t)0x53, (uint8_t)n) != n) return false;
    for (int i = 0; i < n; i++) out[i] = wire->read();
    delayMicroseconds(200);
    return true;
  }

  void readPoints(uint16_t len, bool pointReady, uint32_t nowMs) {
    if (len < 5 || len > sizeof(buf) || !readReg(0x0003, buf, len)) return;
    if (!pointReady || buf[4] > 0x0A || (len - 4) % 6 != 0) return;
    int weight = buf[8];
    if (weight == 0) {
      setTouching(false, nowMs);  // finger lifted
      return;
    }
    x = ((buf[7] & 0xF0) << 4) | buf[5];
    y = ((buf[7] & 0x0F) << 8) | buf[6];
    setTouching(true, nowMs);
    lastPointMs = nowMs;
  }
};
