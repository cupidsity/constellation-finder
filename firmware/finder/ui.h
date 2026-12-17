#pragma once
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sky_data.h"
#include "sky_math.h"
#include "font_pop28.h"
#include "font_pop18.h"
#include "font_round15.h"
#include "font_round13.h"

#define C_SKY_IN    RGB565(64, 14, 60)
#define C_SKY_OUT   RGB565(30, 6, 34)
#define C_RIM       RGB565(74, 18, 56)
#define C_RIM_LINE  RGB565(128, 44, 96)
#define C_PEARL     RGB565(226, 166, 190)
#define C_PEARL_HI  RGB565(255, 236, 244)
#define C_PEARL_LO  RGB565(150, 84, 118)
#define C_HOT       RGB565(255, 92, 170)
#define C_BLUSH     RGB565(255, 210, 230)
#define C_LILAC     RGB565(196, 160, 255)
#define C_MINT      RGB565(150, 235, 200)
#define C_PEACH     RGB565(255, 180, 160)
#define C_RIBBON    RGB565(122, 24, 86)
#define C_RIBBON_LO RGB565(84, 14, 60)
#define C_LINE      RGB565(176, 84, 138)
#define C_LINE_LOW  RGB565(92, 36, 80)
#define C_LABEL     RGB565(200, 132, 176)
#define C_SOFT      RGB565(230, 178, 214)
#define C_HORIZON   RGB565(168, 126, 206)

const float UI_CX = 206, UI_CY = 206;
const float UI_SKY_R = 190;
const float UI_K = 470;
const float UI_FAR = 900;

struct UiStatus {
  int accuracy = 0;
  bool gpsLive = false;
  bool haveLocation = false;
  bool batteryKnown = false;
  int batteryPct = 0;
  bool charging = false;
  int sats = 0;
  bool gpsTalking = false;
  int heard = 0;
  int strong = 0;
  int gpsBytesPerSec = 0;
  bool fixNow = false;
  int utcSecOfDay = -1;
};

struct SkyFrame {
  Mat3 R, W, M;
  double declination;
};

class FinderUi {
 public:
  int identified = -1;

  void begin(Arduino_GFX *g, uint16_t *fb, uint16_t *bg) {
    gfx = g;
    frame = fb;
    background = bg;
    renderBackground();
  }

  void clear() { memcpy(frame, background, 412 * 412 * 2); }

  void drawSky(const SkyFrame &f, const Vec3 *lineVec, const Vec3 *starVec, const Vec3 *labelVec,
               const Vec3 *namedVec, int target, const UiStatus &s, uint32_t nowMs) {
    clear();
    drawHorizon(f);
    int found = drawLines(f, lineVec, target);
    if (found != identified) {
      identified = found;
      bloomStart = nowMs;
    }
    if (identified >= 0 && identified != target) drawFigure(f, lineVec, identified, C_HOT);
    if (target >= 0) drawFigure(f, lineVec, target, C_LILAC);
    drawStars(f, starVec);
    if (identified >= 0) drawBloom(f, lineVec, identified, nowMs);
    takenCount = 0;
    bool searching = !s.gpsLive && s.gpsTalking;
    reserve(120, 18, 292, searching ? 92 : 74);
    reserve(182, 180, 230, 226);
    if (identified >= 0 && identified != target) reserve(60, 294, 352, 392);
    else reserve(130, 352, 282, 382);
    drawLabels(f, labelVec, target);
    drawNamedStars(f, namedVec);
    restoreRim();
    drawReticle();
    drawTarget(f, labelVec, target);
    if (identified >= 0 && identified != target) drawRibbon(SKY_CONSTELLATIONS[identified].name, 324);
    drawPointing(f);
    drawStatus(s);
    if (searching) {
      char text[32];
      snprintf(text, sizeof(text), "hearing %d, %d strong", s.heard, s.strong);
      centered(text, UI_CX, 84, &RoundTiny, C_PEACH);
    }
  }

  void drawWaiting(const UiStatus &s, bool sensorReady) {
    clear();
    drawSparkle(UI_CX - 46, 136, 9, C_BLUSH);
    drawSparkle(UI_CX + 8, 116, 14, C_PEARL_HI);
    drawSparkle(UI_CX + 52, 146, 7, C_LILAC);
    if (!sensorReady) {
      centered("waking the sensor", UI_CX, 206, &PopSmall, C_BLUSH);
    } else {
      char text[32];
      centered("waiting for GPS", UI_CX, 200, &PopSmall, C_BLUSH);
      centered("take me outside", UI_CX, 236, &RoundLabel, C_SOFT);
      if (!s.gpsTalking) {
        centered("no data from the GPS", UI_CX, 266, &RoundLabel, C_HOT);
      } else {
        snprintf(text, sizeof(text), "hearing %d satellites", s.heard);
        centered(text, UI_CX, 266, &RoundLabel, C_LILAC);
        snprintf(text, sizeof(text), "%d strong, needs 4", s.strong);
        centered(text, UI_CX, 292, &RoundLabel, s.strong >= 4 ? C_MINT : C_PEACH);
      }
    }
    drawStatus(s);
  }

  void drawGpsCheck(const UiStatus &s) {
    clear();
    char text[40];
    centered("GPS check", UI_CX, 112, &PopSmall, C_BLUSH);
    if (s.gpsTalking || s.gpsBytesPerSec > 0) {
      snprintf(text, sizeof(text), "data: %d bytes a second", s.gpsBytesPerSec);
      centered(text, UI_CX, 152, &RoundLabel, C_MINT);
    } else {
      centered("no data from the GPS", UI_CX, 152, &RoundLabel, C_HOT);
    }
    snprintf(text, sizeof(text), "hearing %d satellites, %d strong", s.heard, s.strong);
    centered(text, UI_CX, 184, &RoundLabel, C_LILAC);
    if (s.fixNow) snprintf(text, sizeof(text), "fix: yes, using %d", s.sats);
    else snprintf(text, sizeof(text), "fix: not yet");
    centered(text, UI_CX, 216, &RoundLabel, s.fixNow ? C_MINT : C_PEACH);
    if (s.utcSecOfDay >= 0) {
      int t = s.utcSecOfDay;
      snprintf(text, sizeof(text), "GPS clock %02d:%02d:%02d UTC", t / 3600, t / 60 % 60, t % 60);
    } else {
      snprintf(text, sizeof(text), "GPS clock: no update");
    }
    centered(text, UI_CX, 248, &RoundLabel, C_SOFT);
    const char *where = s.gpsLive ? "place: live from GPS" : s.haveLocation ? "place: saved spot" : "place: none yet";
    centered(where, UI_CX, 280, &RoundLabel, s.gpsLive ? C_MINT : C_PEACH);
    centered("tap 3 times to go back", UI_CX, 330, &RoundTiny, C_LABEL);
    drawStatus(s);
  }

  void drawPowerOffPrompt() { drawRibbon("release to turn off", 206); }

  void drawUsbNotice() {
    drawRibbon("plugged into USB", 190);
    centered("unplug to turn off", UI_CX, 238, &RoundLabel, C_BLUSH);
  }

 private:
  Arduino_GFX *gfx = nullptr;
  uint16_t *frame = nullptr;
  uint16_t *background = nullptr;
  uint32_t bloomStart = 0;
  float segDist[SKY_CONSTELLATION_COUNT];
  struct Box { int x0, y0, x1, y1; };
  Box taken[64];
  int takenCount = 0;

  void reserve(int x0, int y0, int x1, int y1) {
    if (takenCount < 64) taken[takenCount++] = {x0, y0, x1, y1};
  }

  bool placeLabel(const char *text, int x, int y, const GFXfont *font, uint16_t color, bool centeredAt) {
    int16_t bx, by;
    uint16_t bw, bh;
    gfx->setFont(font);
    gfx->getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
    int cx = centeredAt ? x - bw / 2 - bx : x;
    int cy = centeredAt ? y - bh / 2 - by : y;
    Box b = {cx + bx - 3, cy + by - 2, cx + bx + bw + 3, cy + by + bh + 2};
    if (!inside(b.x0, b.y0, UI_SKY_R - 4) || !inside(b.x1, b.y0, UI_SKY_R - 4) ||
        !inside(b.x0, b.y1, UI_SKY_R - 4) || !inside(b.x1, b.y1, UI_SKY_R - 4)) return false;
    for (int i = 0; i < takenCount; i++)
      if (b.x0 < taken[i].x1 && b.x1 > taken[i].x0 && b.y0 < taken[i].y1 && b.y1 > taken[i].y0) return false;
    reserve(b.x0, b.y0, b.x1, b.y1);
    gfx->setTextColor(color);
    gfx->setCursor(cx, cy);
    gfx->print(text);
    return true;
  }

  void pill(const char *text, int x, int y, uint16_t color) {
    int w = textWidth(text, &PopSmall) + 22;
    gfx->fillRoundRect(x - w / 2, y - 16, w, 32, 16, C_RIBBON_LO);
    gfx->drawRoundRect(x - w / 2, y - 16, w, 32, 16, color);
    centered(text, x, y, &PopSmall, color);
  }

  static uint16_t blend(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2, float t) {
    return RGB565((uint8_t)(r1 + (r2 - r1) * t), (uint8_t)(g1 + (g2 - g1) * t), (uint8_t)(b1 + (b2 - b1) * t));
  }

  void renderBackground() {
    for (int y = 0; y < 412; y++) {
      for (int x = 0; x < 412; x++) {
        float dx = x - UI_CX + 0.5f, dy = y - UI_CY + 0.5f;
        float r = sqrtf(dx * dx + dy * dy);
        uint16_t c;
        if (r <= UI_SKY_R) {
          float t = r / UI_SKY_R;
          c = blend(64, 14, 60, 30, 6, 34, t * t);
        } else if (r <= 207) {
          c = C_RIM;
        } else {
          c = 0;
        }
        frame[y * 412 + x] = c;
      }
    }
    gfx->drawCircle(UI_CX, UI_CY, UI_SKY_R + 1, C_RIM_LINE);
    const int beads = 92;
    for (int b = 0; b < beads; b++) {
      float a = b * 2 * M_PI / beads;
      float bx = UI_CX + 199 * sinf(a), by = UI_CY - 199 * cosf(a);
      if (fabsf(bx - UI_CX) < 16 && by < UI_CY) continue;
      gfx->fillCircle(bx + 0.8f, by + 0.8f, 5, C_PEARL_LO);
      gfx->fillCircle(bx, by, 5, C_PEARL);
      gfx->fillCircle(bx - 1.6f, by - 1.6f, 2, C_PEARL_HI);
    }
    fillHeart(UI_CX, 8, 8, 0, C_HOT);
    gfx->fillCircle(UI_CX - 4, 5, 1, C_BLUSH);
    memcpy(background, frame, 412 * 412 * 2);
  }

  void restoreRim() {
    for (int y = 0; y < 412; y++) {
      float dy = y - UI_CY + 0.5f;
      int row = y * 412;
      if (fabsf(dy) >= UI_SKY_R) {
        memcpy(frame + row, background + row, 412 * 2);
        continue;
      }
      int hw = (int)sqrtf(UI_SKY_R * UI_SKY_R - dy * dy);
      int left = (int)UI_CX - hw, right = (int)UI_CX + hw;
      memcpy(frame + row, background + row, left * 2);
      memcpy(frame + row + right, background + row + right, (412 - right) * 2);
    }
  }

  bool project(const Vec3 &b, float &sx, float &sy) const {
    return projectToScreen(b, UI_K, UI_CX, UI_CY, sx, sy);
  }

  static bool inside(float x, float y, float r) {
    float dx = x - UI_CX, dy = y - UI_CY;
    return dx * dx + dy * dy < r * r;
  }

  void centered(const char *text, int x, int y, const GFXfont *font, uint16_t color) {
    int16_t bx, by;
    uint16_t bw, bh;
    gfx->setFont(font);
    gfx->getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
    gfx->setTextColor(color);
    gfx->setCursor(x - bw / 2 - bx, y - bh / 2 - by);
    gfx->print(text);
  }

  int textWidth(const char *text, const GFXfont *font) {
    int16_t bx, by;
    uint16_t bw, bh;
    gfx->setFont(font);
    gfx->getTextBounds(text, 0, 0, &bx, &by, &bw, &bh);
    return bw;
  }

  // Heart from the classic parametric curve; the point faces +y rotated by angle.
  void heartPoint(float t, float size, float angle, float &x, float &y) {
    float s = sinf(t);
    float hx = 16 * s * s * s;
    float hy = -(13 * cosf(t) - 5 * cosf(2 * t) - 2 * cosf(3 * t) - cosf(4 * t));
    hx *= size / 16;
    hy *= size / 16;
    x = hx * cosf(angle) - hy * sinf(angle);
    y = hx * sinf(angle) + hy * cosf(angle);
  }

  void fillHeart(float cx, float cy, float size, float angle, uint16_t color) {
    const int N = 28;
    float ox = 0, oy = 0, px = 0, py = 0;
    float c = 2 * size / 16, cxo = -c * sinf(angle), cyo = c * cosf(angle);
    for (int n = 0; n <= N; n++) {
      float x, y;
      heartPoint(n * 2 * M_PI / N, size, angle, x, y);
      if (n > 0) gfx->fillTriangle(cx + cxo, cy + cyo, cx + px, cy + py, cx + x, cy + y, color);
      else { ox = x; oy = y; }
      px = x;
      py = y;
    }
    (void)ox;
    (void)oy;
  }

  void drawHeart(float cx, float cy, float size, uint16_t color) {
    const int N = 40;
    for (int pass = 0; pass < 2; pass++) {
      float sz = size - pass * 1.2f, px = 0, py = 0;
      for (int n = 0; n <= N; n++) {
        float x, y;
        heartPoint(n * 2 * M_PI / N, sz, 0, x, y);
        if (n > 0) gfx->drawLine(cx + px, cy + py, cx + x, cy + y, color);
        px = x;
        py = y;
      }
    }
  }

  void drawSparkle(float x, float y, float len, uint16_t color) {
    float w = fmaxf(1.2f, len * 0.22f);
    gfx->fillTriangle(x, y - len, x - w, y, x + w, y, color);
    gfx->fillTriangle(x, y + len, x - w, y, x + w, y, color);
    gfx->fillTriangle(x - len, y, x, y - w, x, y + w, color);
    gfx->fillTriangle(x + len, y, x, y - w, x, y + w, color);
  }

  void thickLine(float x0, float y0, float x1, float y1, float width, uint16_t color) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) return;
    float nx = -dy / len * width / 2, ny = dx / len * width / 2;
    gfx->fillTriangle(x0 + nx, y0 + ny, x0 - nx, y0 - ny, x1 + nx, y1 + ny, color);
    gfx->fillTriangle(x0 - nx, y0 - ny, x1 - nx, y1 - ny, x1 + nx, y1 + ny, color);
  }

  Vec3 bodyFromTrueEnu(const SkyFrame &f, float e, float n, float u) {
    float D = f.declination * SKY_DEG;
    float em = e * cosf(D) - n * sinf(D), nm = e * sinf(D) + n * cosf(D);
    const Mat3 &R = f.R;
    return {R.m[0][0] * em + R.m[1][0] * nm + R.m[2][0] * u,
            R.m[0][1] * em + R.m[1][1] * nm + R.m[2][1] * u,
            R.m[0][2] * em + R.m[1][2] * nm + R.m[2][2] * u};
  }

  float up(const SkyFrame &f, const Vec3 &e) {
    return f.W.m[2][0] * e.x + f.W.m[2][1] * e.y + f.W.m[2][2] * e.z;
  }

  void drawHorizon(const SkyFrame &f) {
    for (int az = 0; az < 360; az += 3) {
      float a = az * SKY_DEG, sx, sy;
      if (project(bodyFromTrueEnu(f, sinf(a), cosf(a), 0), sx, sy) && inside(sx, sy, UI_SKY_R - 3))
        gfx->fillCircle(sx, sy, az % 15 == 0 ? 2 : 1, C_HORIZON);
    }
    static const char *dirs[] = {"N", "E", "S", "W"};
    for (int q = 0; q < 4; q++) {
      float a = q * 90 * SKY_DEG, sx, sy;
      if (project(bodyFromTrueEnu(f, sinf(a), cosf(a), -0.07f), sx, sy) && inside(sx, sy, UI_SKY_R - 16))
        centered(dirs[q], sx, sy, &RoundLabel, q == 0 ? C_HOT : C_PEACH);
    }
  }

  int drawLines(const SkyFrame &f, const Vec3 *lineVec, int target) {
    for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++) {
      segDist[c] = 1e9;
      const Constellation &con = SKY_CONSTELLATIONS[c];
      float px = 0, py = 0, pu = 0;
      bool prev = false;
      for (int p = con.first; p < con.first + con.count; p++) {
        if (SKY_LINES[p].ra == SKY_BREAK) {
          prev = false;
          continue;
        }
        float sx, sy;
        bool ok = project(f.M.apply(lineVec[p]), sx, sy) && inside(sx, sy, UI_FAR);
        float u = up(f, lineVec[p]);
        if (ok && prev) {
          if (c != target) gfx->drawLine(px, py, sx, sy, (u < 0 && pu < 0) ? C_LINE_LOW : C_LINE);
          if (inside(px, py, UI_SKY_R) || inside(sx, sy, UI_SKY_R)) {
            float vx = sx - px, vy = sy - py, len2 = vx * vx + vy * vy;
            float t = len2 > 0 ? ((UI_CX - px) * vx + (UI_CY - py) * vy) / len2 : 0;
            t = fmaxf(0, fminf(1, t));
            float dx = px + t * vx - UI_CX, dy = py + t * vy - UI_CY;
            segDist[c] = fminf(segDist[c], sqrtf(dx * dx + dy * dy));
          }
        }
        prev = ok;
        px = sx;
        py = sy;
        pu = u;
      }
    }
    int best = -1;
    float bestDist = 70;
    for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++)
      if (segDist[c] < bestDist) {
        bestDist = segDist[c];
        best = c;
      }
    return best;
  }

  void drawFigure(const SkyFrame &f, const Vec3 *lineVec, int c, uint16_t color) {
    const Constellation &con = SKY_CONSTELLATIONS[c];
    float px = 0, py = 0;
    bool prev = false;
    for (int p = con.first; p < con.first + con.count; p++) {
      if (SKY_LINES[p].ra == SKY_BREAK) {
        prev = false;
        continue;
      }
      float sx, sy;
      bool ok = project(f.M.apply(lineVec[p]), sx, sy) && inside(sx, sy, UI_FAR);
      if (ok && prev) thickLine(px, py, sx, sy, 2.4f, color);
      if (ok && inside(sx, sy, UI_SKY_R)) gfx->fillCircle(sx, sy, 3, color);
      prev = ok;
      px = sx;
      py = sy;
    }
  }

  void drawBloom(const SkyFrame &f, const Vec3 *lineVec, int c, uint32_t nowMs) {
    uint32_t age = nowMs - bloomStart;
    if (age > 900) return;
    float t = age / 900.0f;
    float e = 1 - powf(2, -10 * t);
    float len = 4 + 12 * (1 - e);
    const Constellation &con = SKY_CONSTELLATIONS[c];
    for (int p = con.first; p < con.first + con.count; p++) {
      if (SKY_LINES[p].ra == SKY_BREAK) continue;
      float sx, sy;
      if (project(f.M.apply(lineVec[p]), sx, sy) && inside(sx, sy, UI_SKY_R - 8))
        drawSparkle(sx, sy, len, C_PEARL_HI);
    }
  }

  void drawStars(const SkyFrame &f, const Vec3 *starVec) {
    for (int s = SKY_STAR_COUNT - 1; s >= 0; s--) {
      Vec3 b = f.M.apply(starVec[s]);
      if (b.z > 0.3f) continue;
      float sx, sy;
      if (!project(b, sx, sy) || !inside(sx, sy, UI_SKY_R)) continue;
      bool low = up(f, starVec[s]) < 0;
      int mag = SKY_STARS[s].mag;
      if (mag < 15) {
        drawSparkle(sx, sy, low ? 4 : 7, low ? C_LINE : C_PEARL_HI);
        gfx->fillCircle(sx, sy, 2, low ? C_LINE : C_PEARL_HI);
      } else if (mag < 25) {
        gfx->fillCircle(sx, sy, 2, low ? C_LINE_LOW : C_BLUSH);
      } else if (mag < 35) {
        gfx->fillCircle(sx, sy, 1, low ? C_LINE_LOW : C_SOFT);
      } else {
        gfx->drawPixel(sx, sy, low ? C_LINE_LOW : C_LABEL);
      }
    }
  }

  void drawLabels(const SkyFrame &f, const Vec3 *labelVec, int target) {
    for (int c = 0; c < SKY_CONSTELLATION_COUNT; c++) {
      if (c == identified || c == target || SKY_CONSTELLATIONS[c].rank > 2) continue;
      float sx, sy;
      Vec3 b = f.M.apply(labelVec[c]);
      if (b.z > 0 || !project(b, sx, sy) || !inside(sx, sy, UI_SKY_R - 20)) continue;
      placeLabel(SKY_CONSTELLATIONS[c].name, sx, sy, &RoundTiny, C_LABEL, true);
    }
  }

  void drawNamedStars(const SkyFrame &f, const Vec3 *namedVec) {
    for (int s = 0; s < SKY_NAMED_COUNT; s++) {
      float sx, sy;
      Vec3 b = f.M.apply(namedVec[s]);
      if (b.z > 0 || !project(b, sx, sy) || !inside(sx, sy, UI_SKY_R - 10)) continue;
      if (!placeLabel(SKY_NAMED[s].name, sx + 10, sy - 7, &RoundTiny, C_SOFT, false))
        placeLabel(SKY_NAMED[s].name, sx - 10 - textWidth(SKY_NAMED[s].name, &RoundTiny), sy - 7, &RoundTiny, C_SOFT, false);
    }
  }

  void drawReticle() {
    drawHeart(UI_CX, UI_CY - 1, 15, C_HOT);
  }

  void drawRibbon(const char *text, int y) {
    const GFXfont *font = textWidth(text, &PopName) > 236 ? &PopSmall : &PopName;
    int w = textWidth(text, font) + 34, h = font == &PopName ? 44 : 36;
    int x = UI_CX - w / 2, top = y - h / 2;
    int tail = 16;
    gfx->fillTriangle(x - tail, top + 6, x + 4, top + 6, x + 4, top + h + 4, C_RIBBON_LO);
    gfx->fillTriangle(x - tail, top + h + 4, x - tail + 9, top + h / 2 + 5, x + 4, top + h + 4, C_RIBBON_LO);
    gfx->fillTriangle(x + w + tail, top + 6, x + w - 4, top + 6, x + w - 4, top + h + 4, C_RIBBON_LO);
    gfx->fillTriangle(x + w + tail, top + h + 4, x + w + tail - 9, top + h / 2 + 5, x + w - 4, top + h + 4, C_RIBBON_LO);
    gfx->fillRoundRect(x, top, w, h, 10, C_RIBBON);
    gfx->drawRoundRect(x, top, w, h, 10, C_HOT);
    centered(text, UI_CX, y, font, C_BLUSH);
  }

  void drawCupidArrow(float dx, float dy) {
    float tipR = 182, tailR = 120;
    float tx = UI_CX + dx * tipR, ty = UI_CY + dy * tipR;
    float bx = UI_CX + dx * tailR, by = UI_CY + dy * tailR;
    thickLine(bx, by, tx - dx * 10, ty - dy * 10, 3, C_BLUSH);
    for (int k = 0; k < 2; k++) {
      float fx = bx + dx * (4 + k * 8), fy = by + dy * (4 + k * 8);
      thickLine(fx, fy, fx - dx * 9 - dy * 8, fy - dy * 9 + dx * 8, 2.2f, C_LILAC);
      thickLine(fx, fy, fx - dx * 9 + dy * 8, fy - dy * 9 - dx * 8, 2.2f, C_LILAC);
    }
    float angle = atan2f(dy, dx) - M_PI / 2;
    fillHeart(tx - dx * 6, ty - dy * 6, 13, angle, C_HOT);
  }

  void drawTarget(const SkyFrame &f, const Vec3 *labelVec, int target) {
    if (target < 0) return;
    Vec3 b = f.M.apply(labelVec[target]);
    float sx, sy;
    const char *name = SKY_CONSTELLATIONS[target].name;
    if (project(b, sx, sy) && inside(sx, sy, UI_SKY_R - 50)) {
      drawHeart(sx, sy, 22, C_LILAC);
      float py = sy + 46 > 290 ? sy - 44 : sy + 46;
      pill(name, sx, py, C_LILAC);
      return;
    }
    float dx = b.x, dy = -b.y, len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-3f) {
      dx = 0;
      dy = 1;
      len = 1;
    }
    dx /= len;
    dy /= len;
    drawCupidArrow(dx, dy);
    float off = acosf(fmaxf(-1, fminf(1, -b.z))) / SKY_DEG;
    char text[40];
    snprintf(text, sizeof(text), "%s  %d", name, (int)lroundf(off));
    float px = UI_CX - dx * 74, py = UI_CY - dy * 74;
    if (py > 268) py = 268;
    if (py < 104) py = 104;
    int w = textWidth(text, &PopSmall) + 22;
    if (px - w / 2 < UI_CX - 150) px = UI_CX - 150 + w / 2;
    if (px + w / 2 > UI_CX + 150) px = UI_CX + 150 - w / 2;
    pill(text, px, py, C_LILAC);
    gfx->drawCircle(px + w / 2 - 9, py - 7, 3, C_LILAC);
  }

  void drawPointing(const SkyFrame &f) {
    float az, alt;
    viewDirection(f.R, f.declination, az, alt);
    static const char *points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    char text[32];
    int a = (int)lroundf(az) % 360;
    snprintf(text, sizeof(text), "%s %d   up %d", points[(int)((az + 22.5f) / 45) % 8], a, (int)lroundf(alt));
    centered(text, UI_CX, 366, &RoundTiny, C_LILAC);
  }

  void drawBattery(int x, int y, const UiStatus &s) {
    uint16_t color = s.charging ? C_MINT : s.batteryPct < 20 ? C_HOT : C_BLUSH;
    gfx->drawRoundRect(x, y - 7, 30, 14, 7, color);
    int fill = 26 * s.batteryPct / 100;
    if (fill > 3) gfx->fillRoundRect(x + 2, y - 5, fill, 10, 5, color);
    if (s.charging) {
      int bx = x + 15;
      gfx->fillTriangle(bx + 2, y - 8, bx - 4, y + 1, bx + 1, y + 1, C_PEARL_HI);
      gfx->fillTriangle(bx - 1, y - 1, bx + 4, y - 1, bx - 2, y + 8, C_PEARL_HI);
    }
    char text[8];
    snprintf(text, sizeof(text), "%d%%", s.batteryPct);
    gfx->setFont(&RoundTiny);
    gfx->setTextColor(color);
    gfx->setCursor(x + 36, y + 5);
    gfx->print(text);
  }

  void drawStatus(const UiStatus &s) {
    for (int n = 0; n < 3; n++) {
      float x = UI_CX - 20 + n * 20, y = 34;
      if (n < s.accuracy) fillHeart(x, y, 7, 0, s.accuracy == 3 ? C_MINT : C_PEACH);
      else drawHeartSmall(x, y, s.accuracy == 3 ? C_MINT : C_LABEL);
    }
    const char *gps = s.gpsLive ? "GPS" : s.haveLocation ? "saved spot" : "no GPS";
    int w = textWidth(gps, &RoundTiny);
    gfx->setTextColor(s.gpsLive ? C_MINT : C_PEACH);
    gfx->setCursor(UI_CX - 8 - w, 63);
    gfx->print(gps);
    if (s.batteryKnown) drawBattery(UI_CX + 6, 58, s);
  }

  void drawHeartSmall(float cx, float cy, uint16_t color) {
    float px = 0, py = 0;
    for (int n = 0; n <= 24; n++) {
      float x, y;
      heartPoint(n * 2 * M_PI / 24, 7, 0, x, y);
      if (n > 0) gfx->drawLine(cx + px, cy + py, cx + x, cy + y, color);
      px = x;
      py = y;
    }
  }
};
