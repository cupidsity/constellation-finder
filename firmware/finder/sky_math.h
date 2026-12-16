#pragma once
#include <math.h>

struct Vec3 {
  float x, y, z;
};

struct Mat3 {
  float m[3][3];
  Vec3 apply(const Vec3 &v) const {
    return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
  }
};

const double SKY_DEG = M_PI / 180.0;

inline double gmstDeg(double unixSec) {
  double d = unixSec / 86400.0 + 2440587.5 - 2451545.0;
  double t = d / 36525.0;
  double g = 280.46061837 + 360.98564736629 * d + 0.000387933 * t * t - t * t * t / 38710000.0;
  g = fmod(g, 360.0);
  return g < 0 ? g + 360.0 : g;
}

inline double decimalYear(double unixSec) {
  return 1970.0 + unixSec / (365.2425 * 86400.0);
}

inline Vec3 equatorial(float raDeg, float decDeg) {
  float ra = raDeg * SKY_DEG, dec = decDeg * SKY_DEG;
  return {cosf(dec) * cosf(ra), cosf(dec) * sinf(ra), sinf(dec)};
}

// Rows: east, north, up in the compass's (magnetic) frame.
inline Mat3 worldFromEquatorial(double lstDeg, double latDeg, double declinationDeg) {
  float L = lstDeg * SKY_DEG, p = latDeg * SKY_DEG, D = declinationDeg * SKY_DEG;
  float sL = sinf(L), cL = cosf(L), sp = sinf(p), cp = cosf(p), sD = sinf(D), cD = cosf(D);
  float E[3] = {-sL, cL, 0};
  float N[3] = {-sp * cL, -sp * sL, cp};
  Mat3 w;
  for (int c = 0; c < 3; c++) {
    w.m[0][c] = cD * E[c] - sD * N[c];
    w.m[1][c] = sD * E[c] + cD * N[c];
  }
  w.m[2][0] = cp * cL;
  w.m[2][1] = cp * sL;
  w.m[2][2] = sp;
  return w;
}

// Body to world rotation from the BNO085 quaternion.
inline Mat3 rotationFromQuat(float r, float i, float j, float k) {
  Mat3 R;
  R.m[0][0] = 1 - 2 * (j * j + k * k);
  R.m[0][1] = 2 * (i * j - r * k);
  R.m[0][2] = 2 * (i * k + r * j);
  R.m[1][0] = 2 * (i * j + r * k);
  R.m[1][1] = 1 - 2 * (i * i + k * k);
  R.m[1][2] = 2 * (j * k - r * i);
  R.m[2][0] = 2 * (i * k - r * j);
  R.m[2][1] = 2 * (j * k + r * i);
  R.m[2][2] = 1 - 2 * (i * i + j * j);
  return R;
}

inline Mat3 bodyFromEquatorial(const Mat3 &R, const Mat3 &W) {
  Mat3 M;
  for (int a = 0; a < 3; a++)
    for (int b = 0; b < 3; b++)
      M.m[a][b] = R.m[0][a] * W.m[0][b] + R.m[1][a] * W.m[1][b] + R.m[2][a] * W.m[2][b];
  return M;
}

// The screen looks out of the back of the device (-Z). Stereographic projection.
inline bool projectToScreen(const Vec3 &b, float K, float cx, float cy, float &sx, float &sy) {
  float d = 1.0f - b.z;
  if (d < 0.05f) return false;
  sx = cx + K * b.x / d;
  sy = cy - K * b.y / d;
  return true;
}

// Azimuth (true, clockwise from north) and altitude of where the back of the device points.
inline void viewDirection(const Mat3 &R, double declinationDeg, float &azDeg, float &altDeg) {
  float em = -R.m[0][2], nm = -R.m[1][2], up = -R.m[2][2];
  float D = declinationDeg * SKY_DEG;
  float e = em * cosf(D) + nm * sinf(D);
  float n = -em * sinf(D) + nm * cosf(D);
  azDeg = fmodf(atan2f(e, n) / SKY_DEG + 360.0f, 360.0f);
  altDeg = asinf(fmaxf(-1.0f, fminf(1.0f, up))) / SKY_DEG;
}
