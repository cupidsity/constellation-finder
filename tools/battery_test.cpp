// Host test for the battery percent and charging guess:
//   g++ -O2 -I firmware/finder tools/battery_test.cpp -o /tmp/battery_test && /tmp/battery_test
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "battery.h"
int fails = 0;
void expect(const char *what, bool got, bool want) { fails += got != want; printf("%-52s %s\n", what, got == want ? "ok" : "FAIL"); }
float noise() { return ((rand() % 2001) - 1000) / 1000.0f * 0.012f; }
int main() {
  printf("percent 4.2=%d 4.0=%d 3.8=%d 3.7=%d 3.5=%d 3.2=%d\n", batteryPercent(4.2f), batteryPercent(4.0f), batteryPercent(3.8f), batteryPercent(3.7f), batteryPercent(3.5f), batteryPercent(3.2f));
  BatteryWatch w; uint32_t t = 0; float v = 3.85f;
  for (int i = 0; i < 300; i++, t += 2000) { v -= 0.00004f; w.add(v + noise(), t); }
  expect("10 min on battery, slowly draining -> not charging", w.charging, false);
  v += 0.09f;
  for (int i = 0; i < 3; i++, t += 2000) w.add(v + noise(), t);
  expect("plugged in (jumps ~90 mV) -> charging", w.charging, true);
  for (int i = 0; i < 300; i++, t += 2000) { v += 0.0002f; w.add(v + noise(), t); }
  expect("10 min charging, rising -> still charging", w.charging, true);
  v -= 0.09f;
  for (int i = 0; i < 3; i++, t += 2000) w.add(v + noise(), t);
  expect("unplugged (drops ~90 mV) -> not charging", w.charging, false);
  BatteryWatch b; t = 0; v = 3.75f;
  for (int i = 0; i < 200; i++, t += 2000) { v += 0.0002f; b.add(v + noise(), t); }
  expect("booted while already charging -> charging after a few min", b.charging, true);
  BatteryWatch f; t = 0;
  for (int i = 0; i < 300; i++, t += 2000) f.add(4.19f + noise(), t);
  expect("full and plugged in (flat 4.19 V) -> shown as charging", f.charging, true);
  printf("%s\n", fails ? "SOME TESTS FAILED" : "all tests passed");
  return fails;
}
