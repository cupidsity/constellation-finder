#pragma once
#include <math.h>
#include <string.h>

// World Magnetic Model 2025 (NOAA/NGA, public domain), valid 2025-2030.
struct WmmTerm { int n, m; double g, h, gdot, hdot; };
const WmmTerm WMM2025[] = {
  {1, 0, -29351.8, 0.0, 12.0, 0.0},
  {1, 1, -1410.8, 4545.4, 9.7, -21.5},
  {2, 0, -2556.6, 0.0, -11.6, 0.0},
  {2, 1, 2951.1, -3133.6, -5.2, -27.7},
  {2, 2, 1649.3, -815.1, -8.0, -12.1},
  {3, 0, 1361.0, 0.0, -1.3, 0.0},
  {3, 1, -2404.1, -56.6, -4.2, 4.0},
  {3, 2, 1243.8, 237.5, 0.4, -0.3},
  {3, 3, 453.6, -549.5, -15.6, -4.1},
  {4, 0, 895.0, 0.0, -1.6, 0.0},
  {4, 1, 799.5, 278.6, -2.4, -1.1},
  {4, 2, 55.7, -133.9, -6.0, 4.1},
  {4, 3, -281.1, 212.0, 5.6, 1.6},
  {4, 4, 12.1, -375.6, -7.0, -4.4},
  {5, 0, -233.2, 0.0, 0.6, 0.0},
  {5, 1, 368.9, 45.4, 1.4, -0.5},
  {5, 2, 187.2, 220.2, 0.0, 2.2},
  {5, 3, -138.7, -122.9, 0.6, 0.4},
  {5, 4, -142.0, 43.0, 2.2, 1.7},
  {5, 5, 20.9, 106.1, 0.9, 1.9},
  {6, 0, 64.4, 0.0, -0.2, 0.0},
  {6, 1, 63.8, -18.4, -0.4, 0.3},
  {6, 2, 76.9, 16.8, 0.9, -1.6},
  {6, 3, -115.7, 48.8, 1.2, -0.4},
  {6, 4, -40.9, -59.8, -0.9, 0.9},
  {6, 5, 14.9, 10.9, 0.3, 0.7},
  {6, 6, -60.7, 72.7, 0.9, 0.9},
  {7, 0, 79.5, 0.0, -0.0, 0.0},
  {7, 1, -77.0, -48.9, -0.1, 0.6},
  {7, 2, -8.8, -14.4, -0.1, 0.5},
  {7, 3, 59.3, -1.0, 0.5, -0.8},
  {7, 4, 15.8, 23.4, -0.1, 0.0},
  {7, 5, 2.5, -7.4, -0.8, -1.0},
  {7, 6, -11.1, -25.1, -0.8, 0.6},
  {7, 7, 14.2, -2.3, 0.8, -0.2},
  {8, 0, 23.2, 0.0, -0.1, 0.0},
  {8, 1, 10.8, 7.1, 0.2, -0.2},
  {8, 2, -17.5, -12.6, 0.0, 0.5},
  {8, 3, 2.0, 11.4, 0.5, -0.4},
  {8, 4, -21.7, -9.7, -0.1, 0.4},
  {8, 5, 16.9, 12.7, 0.3, -0.5},
  {8, 6, 15.0, 0.7, 0.2, -0.6},
  {8, 7, -16.8, -5.2, -0.0, 0.3},
  {8, 8, 0.9, 3.9, 0.2, 0.2},
  {9, 0, 4.6, 0.0, -0.0, 0.0},
  {9, 1, 7.8, -24.8, -0.1, -0.3},
  {9, 2, 3.0, 12.2, 0.1, 0.3},
  {9, 3, -0.2, 8.3, 0.3, -0.3},
  {9, 4, -2.5, -3.3, -0.3, 0.3},
  {9, 5, -13.1, -5.2, 0.0, 0.2},
  {9, 6, 2.4, 7.2, 0.3, -0.1},
  {9, 7, 8.6, -0.6, -0.1, -0.2},
  {9, 8, -8.7, 0.8, 0.1, 0.4},
  {9, 9, -12.9, 10.0, -0.1, 0.1},
  {10, 0, -1.3, 0.0, 0.1, 0.0},
  {10, 1, -6.4, 3.3, 0.0, 0.0},
  {10, 2, 0.2, 0.0, 0.1, -0.0},
  {10, 3, 2.0, 2.4, 0.1, -0.2},
  {10, 4, -1.0, 5.3, -0.0, 0.1},
  {10, 5, -0.6, -9.1, -0.3, -0.1},
  {10, 6, -0.9, 0.4, 0.0, 0.1},
  {10, 7, 1.5, -4.2, -0.1, 0.0},
  {10, 8, 0.9, -3.8, -0.1, -0.1},
  {10, 9, -2.7, 0.9, -0.0, 0.2},
  {10, 10, -3.9, -9.1, -0.0, -0.0},
  {11, 0, 2.9, 0.0, 0.0, 0.0},
  {11, 1, -1.5, 0.0, -0.0, -0.0},
  {11, 2, -2.5, 2.9, 0.0, 0.1},
  {11, 3, 2.4, -0.6, 0.0, -0.0},
  {11, 4, -0.6, 0.2, 0.0, 0.1},
  {11, 5, -0.1, 0.5, -0.1, -0.0},
  {11, 6, -0.6, -0.3, 0.0, -0.0},
  {11, 7, -0.1, -1.2, -0.0, 0.1},
  {11, 8, 1.1, -1.7, -0.1, -0.0},
  {11, 9, -1.0, -2.9, -0.1, 0.0},
  {11, 10, -0.2, -1.8, -0.1, 0.0},
  {11, 11, 2.6, -2.3, -0.1, 0.0},
  {12, 0, -2.0, 0.0, 0.0, 0.0},
  {12, 1, -0.2, -1.3, 0.0, -0.0},
  {12, 2, 0.3, 0.7, -0.0, 0.0},
  {12, 3, 1.2, 1.0, -0.0, -0.1},
  {12, 4, -1.3, -1.4, -0.0, 0.1},
  {12, 5, 0.6, -0.0, -0.0, -0.0},
  {12, 6, 0.6, 0.6, 0.1, -0.0},
  {12, 7, 0.5, -0.1, -0.0, -0.0},
  {12, 8, -0.1, 0.8, 0.0, 0.0},
  {12, 9, -0.4, 0.1, 0.0, -0.0},
  {12, 10, -0.2, -1.0, -0.1, -0.0},
  {12, 11, -1.3, 0.1, -0.0, 0.0},
  {12, 12, -0.7, 0.2, -0.1, -0.1},
};

// Magnetic declination in degrees (east positive) at sea level.
inline double magneticDeclination(double latDeg, double lonDeg, double year) {
  const int N = 12;
  const double a = 6378.137, b = 6356.7523142, re = 6371.2;
  const double a2 = a * a, b2 = b * b, c2 = a2 - b2, a4 = a2 * a2, b4 = b2 * b2, c4 = a4 - b4;
  const double dtr = M_PI / 180.0;
  static double c[13][13], cd[13][13], tc[13][13], dp[13][13], k[13][13];
  static double snorm[169], p[169];
  static double sp[13], cp[13], fn[13], fm[13], pp[13];
  memset(c, 0, sizeof(c)); memset(cd, 0, sizeof(cd)); memset(tc, 0, sizeof(tc));
  memset(dp, 0, sizeof(dp)); memset(k, 0, sizeof(k)); memset(snorm, 0, sizeof(snorm));
  memset(p, 0, sizeof(p)); memset(sp, 0, sizeof(sp)); memset(cp, 0, sizeof(cp));
  memset(fn, 0, sizeof(fn)); memset(fm, 0, sizeof(fm)); memset(pp, 0, sizeof(pp));

  for (const WmmTerm &t : WMM2025) {
    c[t.m][t.n] = t.g;
    cd[t.m][t.n] = t.gdot;
    if (t.m != 0) {
      c[t.n][t.m - 1] = t.h;
      cd[t.n][t.m - 1] = t.hdot;
    }
  }
  snorm[0] = 1.0;
  for (int n = 1; n <= N; n++) {
    snorm[n] = snorm[n - 1] * (2.0 * n - 1) / n;
    int j = 2;
    for (int m = 0; m <= n; m++) {
      k[m][n] = (double)((n - 1) * (n - 1) - m * m) / ((2.0 * n - 1) * (2.0 * n - 3));
      if (m > 0) {
        double flnmj = (double)((n - m + 1) * j) / (n + m);
        snorm[n + m * 13] = snorm[n + (m - 1) * 13] * sqrt(flnmj);
        j = 1;
        c[n][m - 1] *= snorm[n + m * 13];
        cd[n][m - 1] *= snorm[n + m * 13];
      }
      c[m][n] *= snorm[n + m * 13];
      cd[m][n] *= snorm[n + m * 13];
    }
    fn[n] = n + 1;
    fm[n] = n;
  }
  k[1][1] = 0.0;

  double dt = year - 2025.0;
  double rlat = latDeg * dtr, rlon = lonDeg * dtr;
  double srlon = sin(rlon), srlat = sin(rlat), crlon = cos(rlon), crlat = cos(rlat);
  double srlat2 = srlat * srlat, crlat2 = crlat * crlat;
  sp[0] = 0.0; cp[0] = 1.0; p[0] = 1.0; pp[0] = 1.0; dp[0][0] = 0.0;
  sp[1] = srlon; cp[1] = crlon;

  double alt = 0.0;
  double q = sqrt(a2 - c2 * srlat2);
  double q1 = alt * q;
  double q2 = ((q1 + a2) / (q1 + b2)) * ((q1 + a2) / (q1 + b2));
  double ct = srlat / sqrt(q2 * crlat2 + srlat2);
  double st = sqrt(1.0 - ct * ct);
  double r2 = alt * alt + 2.0 * q1 + (a4 - c4 * srlat2) / (q * q);
  double r = sqrt(r2);
  double d = sqrt(a2 * crlat2 + b2 * srlat2);
  double ca = (alt + d) / r;
  double sa = c2 * crlat * srlat / (r * d);
  for (int m = 2; m <= N; m++) {
    sp[m] = sp[1] * cp[m - 1] + cp[1] * sp[m - 1];
    cp[m] = cp[1] * cp[m - 1] - sp[1] * sp[m - 1];
  }

  double aor = re / r, ar = aor * aor;
  double br = 0, bt = 0, bp = 0, bpp = 0;
  for (int n = 1; n <= N; n++) {
    ar *= aor;
    for (int m = 0; m <= n; m++) {
      if (n == m) {
        p[n + m * 13] = st * p[n - 1 + (m - 1) * 13];
        dp[m][n] = st * dp[m - 1][n - 1] + ct * p[n - 1 + (m - 1) * 13];
      } else if (n == 1 && m == 0) {
        p[n + m * 13] = ct * p[n - 1 + m * 13];
        dp[m][n] = ct * dp[m][n - 1] - st * p[n - 1 + m * 13];
      } else {
        if (m > n - 2) {
          p[n - 2 + m * 13] = 0.0;
          dp[m][n - 2] = 0.0;
        }
        p[n + m * 13] = ct * p[n - 1 + m * 13] - k[m][n] * p[n - 2 + m * 13];
        dp[m][n] = ct * dp[m][n - 1] - st * p[n - 1 + m * 13] - k[m][n] * dp[m][n - 2];
      }
      tc[m][n] = c[m][n] + dt * cd[m][n];
      if (m != 0) tc[n][m - 1] = c[n][m - 1] + dt * cd[n][m - 1];
      double par = ar * p[n + m * 13];
      double temp1, temp2;
      if (m == 0) {
        temp1 = tc[m][n] * cp[m];
        temp2 = tc[m][n] * sp[m];
      } else {
        temp1 = tc[m][n] * cp[m] + tc[n][m - 1] * sp[m];
        temp2 = tc[m][n] * sp[m] - tc[n][m - 1] * cp[m];
      }
      bt -= ar * temp1 * dp[m][n];
      bp += fm[m] * temp2 * par;
      br += fn[n] * temp1 * par;
      if (st == 0.0 && m == 1) {
        pp[n] = (n == 1) ? pp[n - 1] : ct * pp[n - 1] - k[m][n] * pp[n - 2];
        bpp += fm[m] * temp2 * ar * pp[n];
      }
    }
  }
  bp = (st == 0.0) ? bpp : bp / st;
  double bx = -bt * ca - br * sa;
  double by = bp;
  return atan2(by, bx) / dtr;
}
