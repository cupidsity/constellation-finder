// Host test for the sky math and GPS parser:
//   g++ -O2 -I firmware/finder tools/sky_test.cpp -o /tmp/sky_test && /tmp/sky_test
#include <stdio.h>
#include <math.h>
#include "gps.h"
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
  printf("%s\n", fails ? "SOME TESTS FAILED" : "all tests passed");
  return fails;
}
