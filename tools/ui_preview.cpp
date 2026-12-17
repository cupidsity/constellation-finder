// Renders the finder's screen on a computer, using a stand-in for Arduino_GFX,
// so the design can be checked before uploading:
//   g++ -O2 -I firmware/finder tools/ui_preview.cpp -o /tmp/ui_preview && /tmp/ui_preview /tmp/preview
// Writes <prefix>-<scene>.ppm files. The sky uses a made-up place and time.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PROGMEM
#define RGB565(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
typedef struct { uint16_t bitmapOffset; uint8_t width, height, xAdvance; int8_t xOffset, yOffset; } GFXglyph;
typedef struct { uint8_t *bitmap; GFXglyph *glyph; uint16_t first, last; uint8_t yAdvance; } GFXfont;

class Arduino_GFX {
 public:
  uint16_t *fb;
  explicit Arduino_GFX(uint16_t *f) : fb(f) {}
  void drawPixel(int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < 412 && y < 412) fb[y * 412 + x] = c; }
  void fillScreen(uint16_t c) { for (int i = 0; i < 412 * 412; i++) fb[i] = c; }
  void drawFastHLine(int x, int y, int w, uint16_t c) { for (int i = 0; i < w; i++) drawPixel(x + i, y, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { for (int i = 0; i < h; i++) drawPixel(x, y + i, c); }
  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (int n = 0; n < 4000; n++) {
      drawPixel(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  void drawCircleHelper(int x0, int y0, int r, int corners, uint16_t c) {
    int f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
    while (x < y) {
      if (f >= 0) { y--; ddy += 2; f += ddy; }
      x++; ddx += 2; f += ddx;
      if (corners & 4) { drawPixel(x0 + x, y0 + y, c); drawPixel(x0 + y, y0 + x, c); }
      if (corners & 2) { drawPixel(x0 + x, y0 - y, c); drawPixel(x0 + y, y0 - x, c); }
      if (corners & 8) { drawPixel(x0 - y, y0 + x, c); drawPixel(x0 - x, y0 + y, c); }
      if (corners & 1) { drawPixel(x0 - y, y0 - x, c); drawPixel(x0 - x, y0 - y, c); }
    }
  }
  void drawCircle(int x0, int y0, int r, uint16_t c) {
    drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c); drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
    drawCircleHelper(x0, y0, r, 15, c);
  }
  void fillCircleHelper(int x0, int y0, int r, int corners, int delta, uint16_t c) {
    int f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r, px = x, py = y;
    delta++;
    while (x < y) {
      if (f >= 0) { y--; ddy += 2; f += ddy; }
      x++; ddx += 2; f += ddx;
      if (x < (y + 1)) {
        if (corners & 1) drawFastVLine(x0 + x, y0 - y, 2 * y + delta, c);
        if (corners & 2) drawFastVLine(x0 - x, y0 - y, 2 * y + delta, c);
      }
      if (y != py) {
        if (corners & 1) drawFastVLine(x0 + py, y0 - px, 2 * px + delta, c);
        if (corners & 2) drawFastVLine(x0 - py, y0 - px, 2 * px + delta, c);
        py = y;
      }
      px = x;
    }
  }
  void fillCircle(int x0, int y0, int r, uint16_t c) { drawFastVLine(x0, y0 - r, 2 * r + 1, c); fillCircleHelper(x0, y0, r, 3, 0, c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    auto sw = [](int &a, int &b) { int t = a; a = b; b = t; };
    if (y0 > y1) { sw(y0, y1); sw(x0, x1); }
    if (y1 > y2) { sw(y2, y1); sw(x2, x1); }
    if (y0 > y1) { sw(y0, y1); sw(x0, x1); }
    if (y0 == y2) {
      int a = x0, b = x0;
      if (x1 < a) a = x1; else if (x1 > b) b = x1;
      if (x2 < a) a = x2; else if (x2 > b) b = x2;
      drawFastHLine(a, y0, b - a + 1, c);
      return;
    }
    int dx01 = x1 - x0, dy01 = y1 - y0, dx02 = x2 - x0, dy02 = y2 - y0, dx12 = x2 - x1, dy12 = y2 - y1;
    int32_t sa = 0, sb = 0;
    int last = (y1 == y2) ? y1 : y1 - 1, y;
    for (y = y0; y <= last; y++) {
      int a = x0 + sa / dy01, b = x0 + sb / dy02;
      sa += dx01; sb += dx02;
      if (a > b) sw(a, b);
      drawFastHLine(a, y, b - a + 1, c);
    }
    sa = dx12 * (y - y1); sb = dx02 * (y - y0);
    for (; y <= y2; y++) {
      int a = x1 + sa / dy12, b = x0 + sb / dy02;
      sa += dx12; sb += dx02;
      if (a > b) sw(a, b);
      drawFastHLine(a, y, b - a + 1, c);
    }
  }
  void drawRect(int x, int y, int w, int h, uint16_t c) { drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c); drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { for (int i = 0; i < h; i++) drawFastHLine(x, y + i, w, c); }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    int m = (w < h ? w : h) / 2; if (r > m) r = m;
    drawFastHLine(x + r, y, w - 2 * r, c); drawFastHLine(x + r, y + h - 1, w - 2 * r, c);
    drawFastVLine(x, y + r, h - 2 * r, c); drawFastVLine(x + w - 1, y + r, h - 2 * r, c);
    drawCircleHelper(x + r, y + r, r, 1, c); drawCircleHelper(x + w - r - 1, y + r, r, 2, c);
    drawCircleHelper(x + w - r - 1, y + h - r - 1, r, 4, c); drawCircleHelper(x + r, y + h - r - 1, r, 8, c);
  }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    int m = (w < h ? w : h) / 2; if (r > m) r = m;
    fillRect(x + r, y, w - 2 * r, h, c);
    fillCircleHelper(x + w - r - 1, y + r, r, 1, h - 2 * r - 1, c);
    fillCircleHelper(x + r, y + r, r, 2, h - 2 * r - 1, c);
  }
  const GFXfont *font = nullptr;
  int cx = 0, cy = 0;
  uint16_t textColor = 0xFFFF;
  void setFont(const GFXfont *f) { font = f; }
  void setTextColor(uint16_t c) { textColor = c; }
  void setCursor(int x, int y) { cx = x; cy = y; }
  void setTextWrap(bool) {}
  void print(const char *s) {
    for (; *s; s++) {
      uint8_t ch = *s;
      if (ch < font->first || ch > font->last) continue;
      const GFXglyph &g = font->glyph[ch - font->first];
      const uint8_t *bm = font->bitmap + g.bitmapOffset;
      int bit = 0;
      for (int yy = 0; yy < g.height; yy++)
        for (int xx = 0; xx < g.width; xx++, bit++)
          if (bm[bit >> 3] & (0x80 >> (bit & 7))) drawPixel(cx + g.xOffset + xx, cy + g.yOffset + yy, textColor);
      cx += g.xAdvance;
    }
  }
  void getTextBounds(const char *s, int16_t x, int16_t y, int16_t *x1, int16_t *y1, uint16_t *w, uint16_t *h) {
    int minx = 32767, miny = 32767, maxx = -32768, maxy = -32768, px = x;
    for (; *s; s++) {
      uint8_t ch = *s;
      if (ch < font->first || ch > font->last) continue;
      const GFXglyph &g = font->glyph[ch - font->first];
      if (g.width && g.height) {
        int ax = px + g.xOffset, ay = y + g.yOffset;
        if (ax < minx) minx = ax;
        if (ay < miny) miny = ay;
        if (ax + g.width - 1 > maxx) maxx = ax + g.width - 1;
        if (ay + g.height - 1 > maxy) maxy = ay + g.height - 1;
      }
      px += g.xAdvance;
    }
    if (maxx < minx) { *x1 = x; *y1 = y; *w = 0; *h = 0; return; }
    *x1 = minx; *y1 = miny; *w = maxx - minx + 1; *h = maxy - miny + 1;
  }
};

#include "ui.h"
#include "gps.h"

static uint16_t fb[412 * 412], bg[412 * 412];
static Vec3 starVec[SKY_STAR_COUNT], lineVec[sizeof(SKY_LINES) / sizeof(SKY_LINES[0])];
static Vec3 labelVec[SKY_CONSTELLATION_COUNT], namedVec[SKY_NAMED_COUNT];

void save(const char *prefix, const char *scene) {
  char path[256];
  snprintf(path, sizeof(path), "%s-%s.ppm", prefix, scene);
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6 412 412 255\n");
  for (int i = 0; i < 412 * 412; i++) {
    uint16_t c = fb[i];
    unsigned char rgb[3] = {(unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("wrote %s\n", path);
}

Mat3 lookAt(double azDeg, double altDeg) {
  double a = azDeg * SKY_DEG, h = altDeg * SKY_DEG;
  double v[3] = {cos(h) * sin(a), cos(h) * cos(a), sin(h)};
  double z[3] = {-v[0], -v[1], -v[2]};
  double up[3] = {0, 0, 1}, d = up[0] * z[0] + up[1] * z[1] + up[2] * z[2];
  double y[3] = {up[0] - d * z[0], up[1] - d * z[1], up[2] - d * z[2]};
  double n = sqrt(y[0] * y[0] + y[1] * y[1] + y[2] * y[2]);
  for (double &c : y) c /= n;
  double x[3] = {y[1] * z[2] - y[2] * z[1], y[2] * z[0] - y[0] * z[2], y[0] * z[1] - y[1] * z[0]};
  Mat3 R;
  for (int r = 0; r < 3; r++) { R.m[r][0] = x[r]; R.m[r][1] = y[r]; R.m[r][2] = z[r]; }
  return R;
}

int main(int argc, char **argv) {
  const char *prefix = argc > 1 ? argv[1] : "/tmp/preview";
  for (int s = 0; s < SKY_STAR_COUNT; s++) starVec[s] = equatorial(SKY_STARS[s].ra / 100.0f, SKY_STARS[s].dec / 100.0f);
  for (size_t p = 0; p < sizeof(SKY_LINES) / sizeof(SKY_LINES[0]); p++)
    if (SKY_LINES[p].ra != SKY_BREAK) lineVec[p] = equatorial(SKY_LINES[p].ra / 100.0f, SKY_LINES[p].dec / 100.0f);
  for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++) labelVec[c] = equatorial(SKY_CONSTELLATIONS[c].ra / 100.0f, SKY_CONSTELLATIONS[c].dec / 100.0f);
  for (int s = 0; s < SKY_NAMED_COUNT; s++) namedVec[s] = equatorial(SKY_NAMED[s].ra / 100.0f, SKY_NAMED[s].dec / 100.0f);

  Arduino_GFX gfx(fb);
  FinderUi ui;
  ui.begin(&gfx, fb, bg);

  const double lat = 40.0, lon = -100.0;
  double utc = unixTime(2026, 12, 17, 4, 0, 0);
  double lst = fmod(gmstDeg(utc) + lon + 720.0, 360.0);
  SkyFrame f;
  f.declination = 0;
  f.W = worldFromEquatorial(lst, lat, f.declination);

  UiStatus st;
  st.accuracy = 3; st.gpsLive = true; st.haveLocation = true; st.batteryKnown = true; st.batteryPct = 82; st.charging = false; st.sats = 9;

  int orion = -1, uma = -1;
  for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++) {
    if (!strcmp(SKY_CONSTELLATIONS[c].name, "Orion")) orion = c;
    if (!strcmp(SKY_CONSTELLATIONS[c].name, "Ursa Major")) uma = c;
  }
  Vec3 o = f.W.apply(labelVec[orion]);
  double oaz = atan2(o.x, o.y) / SKY_DEG, oalt = asin(o.z) / SKY_DEG;
  printf("Orion label at az %.1f alt %.1f\n", oaz, oalt);

  f.R = lookAt(oaz, oalt);
  f.M = bodyFromEquatorial(f.R, f.W);
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 10000);
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 12000);
  save(prefix, "identify");

  ui.identified = -1;
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 20000);
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 20120);
  save(prefix, "bloom");

  st.charging = true; st.batteryPct = 64;
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, uma, st, 30000);
  save(prefix, "find");

  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, orion, st, 35000);
  save(prefix, "target-found");

  f.R = lookAt(oaz - 25, 12);
  f.M = bodyFromEquatorial(f.R, f.W);
  st.accuracy = 1; st.gpsLive = false; st.charging = false; st.batteryPct = 14;
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, orion, st, 40000);
  save(prefix, "target-onscreen");

  st.gpsTalking = true; st.heard = 6; st.strong = 3;
  ui.identified = -1;
  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 45000);
  save(prefix, "searching");

  st.accuracy = 3; st.gpsTalking = true; st.gpsBytesPerSec = 1934; st.heard = 11; st.strong = 7;
  st.fixNow = true; st.sats = 9; st.utcSecOfDay = 23 * 3600 + 47 * 60 + 12; st.gpsLive = true; st.haveLocation = true;
  ui.drawGpsCheck(st);
  save(prefix, "gps-check");
  st.gpsTalking = false; st.gpsBytesPerSec = 0; st.heard = 0; st.strong = 0; st.fixNow = false; st.gpsLive = false;
  ui.drawGpsCheck(st);
  save(prefix, "gps-check-nodata");

  st.accuracy = 0; st.haveLocation = false; st.sats = 0; st.gpsTalking = true; st.heard = 6; st.strong = 3;
  ui.drawWaiting(st, true);
  save(prefix, "waiting");

  st.gpsTalking = false;
  ui.drawWaiting(st, true);
  save(prefix, "waiting-nodata");

  ui.drawSky(f, lineVec, starVec, labelVec, namedVec, -1, st, 50000);
  ui.drawPowerOffPrompt();
  save(prefix, "poweroff");
  return 0;
}
