// Host test for the sky math and GPS parser:
//   g++ -O2 -I firmware/finder tools/sky_test.cpp -o /tmp/sky_test && /tmp/sky_test
#include <stdio.h>
#include <math.h>
#include "gps.h"
#include "taps.h"
#include "sky_math.h"
int fails = 0;
void check(const char *what, double got, double want, double tol) {
  bool ok = fabs(got - want) <= tol; fails += !ok;
  printf("%-46s got %10.4f want %10.4f %s\n", what, got, want, ok ? "ok" : "FAIL");
}
Vec3 enu(double azDeg, double altDeg) {  // true ENU unit vector
  double a = azDeg * SKY_DEG, h = altDeg * SKY_DEG;
  return {(float)(cos(h) * sin(a)), (float)(cos(h) * cos(a)), (float)sin(h)};
}
void quatFromMat(const double m[3][3], float &r, float &i, float &j, float &k) {
  double t = m[0][0] + m[1][1] + m[2][2];
  if (t > 0) { double s = sqrt(t + 1) * 2; r = s / 4; i = (m[2][1] - m[1][2]) / s; j = (m[0][2] - m[2][0]) / s; k = (m[1][0] - m[0][1]) / s; }
  else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) { double s = sqrt(1 + m[0][0] - m[1][1] - m[2][2]) * 2; r = (m[2][1] - m[1][2]) / s; i = s / 4; j = (m[0][1] + m[1][0]) / s; k = (m[0][2] + m[2][0]) / s; }
  else if (m[1][1] > m[2][2]) { double s = sqrt(1 + m[1][1] - m[0][0] - m[2][2]) * 2; r = (m[0][2] - m[2][0]) / s; i = (m[0][1] + m[1][0]) / s; j = s / 4; k = (m[1][2] + m[2][1]) / s; }
  else { double s = sqrt(1 + m[2][2] - m[0][0] - m[1][1]) * 2; r = (m[1][0] - m[0][1]) / s; i = (m[0][2] + m[2][0]) / s; j = (m[1][2] + m[2][1]) / s; k = s / 4; }
}
int main() {
  check("GMST 1987-04-10 00:00 UT (Meeus 12.a)", gmstDeg(unixTime(1987, 4, 10, 0, 0, 0)), 197.693195, 1e-4);
  check("GMST 1987-04-10 19:21 UT (Meeus 12.b)", gmstDeg(unixTime(1987, 4, 10, 19, 21, 0)), 128.737873, 1e-4);
  check("unix time 2026-12-16 00:00", (double)unixTime(2026, 12, 16, 0, 0, 0), 1797379200.0, 0);

  double lat = 40, lst = 123.4, decl = 0;
  Mat3 W = worldFromEquatorial(lst, lat, decl);
  Vec3 pol = W.apply(equatorial(37.95, 89.264));
  check("Polaris altitude at lat 40 (~40 +-0.74)", asin(pol.z) / SKY_DEG, 40.0, 0.75);
  Vec3 zen = W.apply(equatorial(lst, lat));
  check("star with RA=LST, Dec=lat is at zenith", asin(zen.z) / SKY_DEG, 90.0, 0.05);
  Vec3 hzE = W.apply(equatorial(lst + 90, 0));
  check("RA=LST+90, Dec 0: rises due east (az)", atan2(hzE.x, hzE.y) / SKY_DEG, 90.0, 0.01);
  check("  ...on the horizon (alt)", asin(hzE.z) / SKY_DEG, 0.0, 0.01);

  // Device held up facing east: back (-Z) -> east, screen top (+Y) -> up, X -> south.
  double m[3][3] = {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}};
  float r, i, j, k; quatFromMat(m, r, i, j, k);
  Mat3 R = rotationFromQuat(r, i, j, k);
  float az, alt; viewDirection(R, 0, az, alt);
  check("view azimuth when facing east", az, 90.0, 0.01);
  check("view altitude when facing east", alt, 0.0, 0.01);
  Mat3 M = bodyFromEquatorial(R, W);
  float sx, sy;
  projectToScreen(M.apply(equatorial(lst + 90, 0)), 500, 206, 206, sx, sy);
  check("due-east star lands at screen center x", sx, 206, 0.5);
  check("due-east star lands at screen center y", sy, 206, 0.5);
  Mat3 R0 = R;
  // a point 10 deg south of east and 10 deg up, built directly in world coords
  Vec3 w = enu(100, 10), b = {R0.m[0][0] * w.x + R0.m[1][0] * w.y + R0.m[2][0] * w.z,
                              R0.m[0][1] * w.x + R0.m[1][1] * w.y + R0.m[2][1] * w.z,
                              R0.m[0][2] * w.x + R0.m[1][2] * w.y + R0.m[2][2] * w.z};
  projectToScreen(b, 500, 206, 206, sx, sy);
  printf("az 100 alt 10 -> screen (%.1f, %.1f): should be right of and above center\n", sx, sy);
  fails += !(sx > 206 && sy < 206);

  // declination: compass frame is rotated, so the same true direction must still land at center
  double D = 12.0, DR = D * SKY_DEG;
  double mm[3][3] = {{0, 0, -cos(DR)}, {-1, 0, 0}, {0, 1, 0}};
  // facing true east = magnetic az 90-12 = 78: back -> (sin78, cos78, 0) in magnetic ENU
  double a78 = 78 * SKY_DEG;
  double back[3] = {sin(a78), cos(a78), 0}, top[3] = {0, 0, 1};
  double x[3] = {top[1] * -back[2] - top[2] * -back[1], top[2] * -back[0] - top[0] * -back[2], top[0] * -back[1] - top[1] * -back[0]};
  for (int a = 0; a < 3; a++) { mm[a][0] = x[a]; mm[a][1] = top[a]; mm[a][2] = -back[a]; }
  quatFromMat(mm, r, i, j, k);
  R = rotationFromQuat(r, i, j, k);
  viewDirection(R, D, az, alt);
  check("true view azimuth with 12 deg declination", az, 90.0, 0.01);
  M = bodyFromEquatorial(R, worldFromEquatorial(lst, lat, D));
  projectToScreen(M.apply(equatorial(lst + 90, 0)), 500, 206, 206, sx, sy);
  check("due-east star at center with declination x", sx, 206, 0.5);
  check("due-east star at center with declination y", sy, 206, 0.5);

  NmeaReader g;
  const char *s = "$GNRMC,123519.00,A,4807.038,N,01131.000,E,0.1,0.0,161226,,,A*4E\r\n";
  for (const char *p = s; *p; p++) g.feed(*p, 1000);
  check("RMC time parsed", g.state.utc, (double)unixTime(2026, 12, 16, 12, 35, 19), 0.01);
  check("RMC lat parsed", g.state.lat, 48.1173, 1e-4);
  check("RMC lon parsed", g.state.lon, 11.516667, 1e-4);

  // satellites heard, from GSV messages
  auto send = [](NmeaReader &r, const char *body, uint32_t ms) {
    uint8_t sum = 0;
    for (const char *c = body; *c; c++) sum ^= (uint8_t)*c;
    char buf[120];
    snprintf(buf, sizeof(buf), "$%s*%02X\r\n", body, sum);
    for (const char *c = buf; *c; c++) r.feed(*c, ms);
  };
  NmeaReader v;
  const char *real = "$GBGSV,1,1,01,28,65,008,24,1*40\r\n";  // captured from the M100
  for (const char *c = real; *c; c++) v.feed(*c, 1000);
  check("real GSV line: 1 heard", v.state.heard, 1, 0);
  check("real GSV line: signal 24 is not strong", v.state.strong, 0, 0);
  send(v, "GPGSV,2,1,07,01,11,041,30,03,27,071,,06,54,221,22,11,20,220,41,1", 1100);
  check("half a GPS group is not counted yet", v.state.heard, 1, 0);
  send(v, "GPGSV,2,2,07,14,63,114,28,17,57,015,,19,54,318,19,1", 1120);
  check("GPS group done: 5 heard + 1 BeiDou", v.state.heard, 6, 0);
  check("strong ones (25+): 30, 41, 28", v.state.strong, 3, 0);
  send(v, "GPGSV,1,1,04,01,11,041,30,03,27,071,31,06,54,221,32,11,20,220,33,1", 1500);
  check("4 satellites in one line with a signal id", v.state.heard, 5, 0);
  send(v, "GAGSV,1,1,00,7", 5000);
  check("old groups drop out after 3 s", v.state.heard, 0, 0);
  NmeaReader e;
  send(e, "GQGSV,1,1,00,0", 1000);
  check("no satellites in view", e.state.heard, 0, 0);

  // triple tap
  auto tap = [](TapCounter &t, uint32_t at, uint32_t hold) {
    bool a = t.update(true, at);
    bool b = t.update(false, at + hold);
    return a || b;
  };
  TapCounter t3;
  bool got = tap(t3, 1000, 90) | tap(t3, 1300, 90) | tap(t3, 1600, 90);
  check("three quick taps trigger", got, 1, 0);
  TapCounter slow;
  got = tap(slow, 1000, 90) | tap(slow, 2000, 90) | tap(slow, 3000, 90);
  check("three slow taps do not", got, 0, 0);
  TapCounter hold;
  got = tap(hold, 1000, 90) | tap(hold, 1300, 900) | tap(hold, 2400, 90);
  check("a long press in the middle resets", got, 0, 0);
  TapCounter four;
  got = tap(four, 1000, 90) | tap(four, 1300, 90) | tap(four, 1600, 90);
  bool again = tap(four, 1900, 90);
  check("the 4th tap starts a new count", again, 0, 0);
  TapCounter lost;
  got = lost.onPress(1000) | lost.onPress(1250) | lost.onPress(1500);
  check("presses count even if a lift was missed", got, 1, 0);
  printf("%s\n", fails ? "SOME TESTS FAILED" : "all tests passed");
  return fails;
}
