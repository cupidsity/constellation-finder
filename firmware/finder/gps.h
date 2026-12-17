#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

inline int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = (int)(y - era * 400);
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

inline int64_t unixTime(int y, int mo, int d, int h, int mi, int s) {
  return daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + s;
}

struct GpsState {
  bool timeValid = false;
  bool posValid = false;
  double utc = 0;
  uint32_t utcAtMs = 0;
  double lat = 0;
  double lon = 0;
  int sats = 0;
  bool fixNow = false;
  int heard = 0;
  int strong = 0;
  uint32_t heardAtMs = 0;
};

const int GPS_STRONG_SNR = 25;

class NmeaReader {
 public:
  GpsState state;
  uint32_t bytes = 0, goodLines = 0, badLines = 0, gsvLines = 0;

  bool feed(char c, uint32_t nowMs) {
    bytes++;
    if (c == '$') {
      len = 0;
      line[len++] = c;
      return false;
    }
    if (len == 0) return false;
    if (c == '\r' || c == '\n') {
      line[len] = 0;
      len = 0;
      return parse(nowMs);
    }
    if (len < (int)sizeof(line) - 1) line[len++] = c;
    else len = 0;
    return false;
  }

 private:
  char line[100];
  int len = 0;

  // Satellites in view arrive per constellation (GP, GL, GA, GB, ...) as a
  // group of GSV messages; a group's counts are kept once its last message arrives.
  struct GsvGroup {
    char id[3] = {0};
    int count = 0, strong = 0, pendingCount = 0, pendingStrong = 0;
    uint32_t at = 0;
  };
  GsvGroup groups[8];

  GsvGroup *group(const char *talker) {
    for (auto &g : groups)
      if (g.id[0] == talker[0] && g.id[1] == talker[1]) return &g;
    for (auto &g : groups)
      if (!g.id[0]) {
        g.id[0] = talker[0];
        g.id[1] = talker[1];
        return &g;
      }
    return nullptr;
  }

  static int hexVal(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  }

  static double coord(const char *f, const char *hemi, int degDigits) {
    if (!*f) return 0;
    char deg[4] = {0};
    memcpy(deg, f, degDigits);
    double v = atof(deg) + atof(f + degDigits) / 60.0;
    return (*hemi == 'S' || *hemi == 'W') ? -v : v;
  }

  bool parse(uint32_t nowMs) {
    char *star = strchr(line, '*');
    if (!star || strlen(star) < 3) return false;
    uint8_t sum = 0;
    for (char *p = line + 1; p < star; p++) sum ^= (uint8_t)*p;
    int hi = hexVal(star[1]), lo = hexVal(star[2]);
    if (hi < 0 || lo < 0 || sum != hi * 16 + lo) {
      badLines++;
      return false;
    }
    goodLines++;
    *star = 0;

    const char *f[24];
    int n = 0;
    char *p = line;
    while (n < 24) {
      f[n++] = p;
      char *comma = strchr(p, ',');
      if (!comma) break;
      *comma = 0;
      p = comma + 1;
    }
    if (strlen(f[0]) < 6) return false;
    const char *type = f[0] + 3;

    if (!strcmp(type, "RMC") && n >= 10) {
      if (strlen(f[1]) >= 6 && strlen(f[9]) == 6) {
        int hh = (f[1][0] - '0') * 10 + (f[1][1] - '0');
        int mm = (f[1][2] - '0') * 10 + (f[1][3] - '0');
        double ss = atof(f[1] + 4);
        int dd = (f[9][0] - '0') * 10 + (f[9][1] - '0');
        int mo = (f[9][2] - '0') * 10 + (f[9][3] - '0');
        int yy = 2000 + (f[9][4] - '0') * 10 + (f[9][5] - '0');
        if (yy >= 2024 && mo >= 1 && mo <= 12 && dd >= 1 && dd <= 31) {
          state.utc = unixTime(yy, mo, dd, hh, mm, 0) + ss;
          state.utcAtMs = nowMs;
          state.timeValid = true;
        }
      }
      state.fixNow = f[2][0] == 'A';
      if (f[2][0] == 'A' && *f[3] && *f[5]) {
        state.lat = coord(f[3], f[4], 2);
        state.lon = coord(f[5], f[6], 3);
        state.posValid = true;
      }
      return true;
    }
    if (!strcmp(type, "GGA") && n >= 8) {
      state.sats = atoi(f[7]);
      return true;
    }
    if (!strcmp(type, "GSV") && n >= 4) {
      int total = atoi(f[1]), num = atoi(f[2]);
      gsvLines++;
      GsvGroup *g = group(f[0] + 1);
      if (!g || total < 1 || num < 1 || num > total) return false;
      if (num == 1) g->pendingCount = g->pendingStrong = 0;
      for (int i = 7; i < n; i += 4) {
        int snr = atoi(f[i]);
        if (snr > 0) {
          g->pendingCount++;
          if (snr >= GPS_STRONG_SNR) g->pendingStrong++;
        }
      }
      if (num == total) {
        g->count = g->pendingCount;
        g->strong = g->pendingStrong;
        g->at = nowMs;
      }
      state.heard = state.strong = 0;
      for (auto &x : groups) {
        if (x.id[0] && x.at && nowMs - x.at < 3000) {
          state.heard += x.count;
          state.strong += x.strong;
        }
      }
      state.heardAtMs = nowMs;
      return true;
    }
    return false;
  }
};
