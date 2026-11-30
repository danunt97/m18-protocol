// OLED status display of the M18 bridge (0.96" SSD1306, 128x64, I2C) - drawing part.
//
// Pure C++ without Arduino: a 1-bit frame buffer in the SSD1306 page layout, a 5x7 font
// (ASCII plus ä ö ü Ä Ö Ü ß ° …), proportional Barlow fonts (m18_oled_fonts.h), a parser that takes the few values the display needs from
// a SCAN result, and the screen layout. The sketch fills an OledView, calls render() and
// sends the changed pages over I2C. The PC test (test/sim_bridge.cpp) uses the same code.

#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "m18_oled_fonts.h"

namespace m18 {

// ------------------------------------------------------------------ font
// 5 columns per glyph, bit 0 = top row. Characters 0x20..0x7E, then the extras below.
static const uint8_t OLED_FONT[][5] = {
  {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5F,0x00,0x00}, {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7F,0x14,0x7F,0x14},  //  !"#
  {0x24,0x2A,0x7F,0x2A,0x12}, {0x23,0x13,0x08,0x64,0x62}, {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},  // $%&'
  {0x00,0x1C,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1C,0x00}, {0x08,0x2A,0x1C,0x2A,0x08}, {0x08,0x08,0x3E,0x08,0x08},  // ()*+
  {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08}, {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},  // ,-./
  {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00}, {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4B,0x31},  // 0123
  {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39}, {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},  // 4567
  {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}, {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},  // 89:;
  {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14}, {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},  // <=>?
  {0x32,0x49,0x79,0x41,0x3E}, {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36}, {0x3E,0x41,0x41,0x41,0x22},  // @ABC
  {0x7F,0x41,0x41,0x22,0x1C}, {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01}, {0x3E,0x41,0x49,0x49,0x7A},  // DEFG
  {0x7F,0x08,0x08,0x08,0x7F}, {0x00,0x41,0x7F,0x41,0x00}, {0x20,0x40,0x41,0x3F,0x01}, {0x7F,0x08,0x14,0x22,0x41},  // HIJK
  {0x7F,0x40,0x40,0x40,0x40}, {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F}, {0x3E,0x41,0x41,0x41,0x3E},  // LMNO
  {0x7F,0x09,0x09,0x09,0x06}, {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},  // PQRS
  {0x01,0x01,0x7F,0x01,0x01}, {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F}, {0x3F,0x40,0x38,0x40,0x3F},  // TUVW
  {0x63,0x14,0x08,0x14,0x63}, {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7F,0x41,0x41,0x00},  // XYZ[
  {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},  // \]^_
  {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78}, {0x7F,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20},  // `abc
  {0x38,0x44,0x44,0x48,0x7F}, {0x38,0x54,0x54,0x54,0x18}, {0x08,0x7E,0x09,0x01,0x02}, {0x0C,0x52,0x52,0x52,0x3E},  // defg
  {0x7F,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7D,0x40,0x00}, {0x20,0x40,0x44,0x3D,0x00}, {0x7F,0x10,0x28,0x44,0x00},  // hijk
  {0x00,0x41,0x7F,0x40,0x00}, {0x7C,0x04,0x18,0x04,0x78}, {0x7C,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38},  // lmno
  {0x7C,0x14,0x14,0x14,0x08}, {0x08,0x14,0x14,0x18,0x7C}, {0x7C,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},  // pqrs
  {0x04,0x3F,0x44,0x40,0x20}, {0x3C,0x40,0x40,0x20,0x7C}, {0x1C,0x20,0x40,0x20,0x1C}, {0x3C,0x40,0x30,0x40,0x3C},  // tuvw
  {0x44,0x28,0x10,0x28,0x44}, {0x0C,0x50,0x50,0x50,0x3C}, {0x44,0x64,0x54,0x4C,0x44}, {0x00,0x08,0x36,0x41,0x00},  // xyz{
  {0x00,0x00,0x7F,0x00,0x00}, {0x00,0x41,0x36,0x08,0x00}, {0x08,0x04,0x08,0x10,0x08},                              // |}~
  // extras (index 95..)
  {0x20,0x55,0x54,0x55,0x78}, {0x38,0x45,0x44,0x45,0x38}, {0x3C,0x41,0x40,0x21,0x7C},                              // ä ö ü
  {0x7C,0x13,0x12,0x13,0x7C}, {0x3C,0x43,0x42,0x43,0x3C}, {0x3C,0x41,0x40,0x41,0x3C},                              // Ä Ö Ü
  {0x7E,0x01,0x49,0x4E,0x30}, {0x00,0x06,0x09,0x09,0x06}, {0x40,0x00,0x40,0x00,0x40},                              // ß ° …
};

// Next character of a UTF-8 string as a font index; advances *s. Unknown characters -> '?'.
inline int oledGlyph(const char*& s) {
  unsigned char c = (unsigned char)*s++;
  if (c >= 0x20 && c < 0x7F) return c - 0x20;
  if (c == 0xC3 && *s) {
    unsigned char d = (unsigned char)*s++;
    switch (d) {
      case 0xA4: return 95; case 0xB6: return 96; case 0xBC: return 97;
      case 0x84: return 98; case 0x96: return 99; case 0x9C: return 100;
      case 0x9F: return 101;
    }
    return '?' - 0x20;
  }
  if (c == 0xC2 && *s) { unsigned char d = (unsigned char)*s++; return d == 0xB0 ? 102 : '?' - 0x20; }
  if (c == 0xE2 && s[0] && s[1]) {                           // – — … typographic dashes / ellipsis
    unsigned char d = (unsigned char)s[0], e = (unsigned char)s[1];
    s += 2;
    if (d == 0x80 && (e == 0x93 || e == 0x94)) return '-' - 0x20;
    if (d == 0x80 && e == 0xA6) return 103;
    return '?' - 0x20;
  }
  while ((*s & 0xC0) == 0x80) s++;                          // skip the rest of another sequence
  return '?' - 0x20;
}

// ----------------------------------------------------------- frame buffer
class OledCanvas {
 public:
  static const int W = 128, H = 64, PAGES = H / 8;
  uint8_t fb[W * PAGES];

  OledCanvas() { clear(); }
  void clear() { memset(fb, 0, sizeof(fb)); }
  void pixel(int x, int y, bool on = true) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    uint8_t& b = fb[x + (y / 8) * W];
    if (on) b |= (uint8_t)(1 << (y & 7)); else b &= (uint8_t)~(1 << (y & 7));
  }
  bool get(int x, int y) const {
    if (x < 0 || y < 0 || x >= W || y >= H) return false;
    return fb[x + (y / 8) * W] >> (y & 7) & 1;
  }
  void fillRect(int x, int y, int w, int h, bool on = true) {
    for (int i = x; i < x + w; i++) for (int j = y; j < y + h; j++) pixel(i, j, on);
  }
  void rect(int x, int y, int w, int h) {
    for (int i = x; i < x + w; i++) { pixel(i, y); pixel(i, y + h - 1); }
    for (int j = y; j < y + h; j++) { pixel(x, j); pixel(x + w - 1, j); }
  }
  void hline(int x, int y, int w) { for (int i = x; i < x + w; i++) pixel(i, y); }

  // Width in pixels (6 per character and scale, without the gap after the last one).
  static int textWidth(const char* s, int scale = 1) {
    int n = 0;
    while (*s) { oledGlyph(s); n++; }
    return n ? (n * 6 - 1) * scale : 0;
  }
  // Draws UTF-8 text with its top left corner at x/y; returns the x after the text.
  int text(int x, int y, const char* s, int scale = 1, bool on = true) {
    while (*s) {
      const uint8_t* g = OLED_FONT[oledGlyph(s)];
      for (int c = 0; c < 5; c++)
        for (int r = 0; r < 7; r++)
          if (g[c] >> r & 1) fillRect(x + c * scale, y + r * scale, scale, scale, on);
      x += 6 * scale;
    }
    return x;
  }
  void textCenter(int y, const char* s, int scale = 1) { text((W - textWidth(s, scale)) / 2, y, s, scale); }
  void textRight(int y, const char* s, int scale = 1) { text(W - textWidth(s, scale), y, s, scale); }

  // ---- the 5x7 font with proportional spacing ("small" text): narrow glyphs take less room
  static int span(int i, int& a) {
    const uint8_t* g = OLED_FONT[i];
    a = 0;
    int b = 4;
    while (a < 5 && !g[a]) a++;
    while (b > a && !g[b]) b--;
    return a > 4 ? 0 : b - a + 1;                            // 0 = empty (space)
  }
  static int textWidthS(const char* s) {
    int w = 0;
    while (*s) { int a, n = span(oledGlyph(s), a); w += n ? n + 1 : 3; }
    return w > 0 ? w - 1 : 0;
  }
  int textS(int x, int y, const char* s, bool on = true) {
    while (*s) {
      int i = oledGlyph(s), a, n = span(i, a);
      if (!n) { x += 3; continue; }
      for (int c = 0; c < n; c++)
        for (int r = 0; r < 7; r++)
          if (OLED_FONT[i][a + c] >> r & 1) pixel(x + c, y + r, on);
      x += n + 1;
    }
    return x;
  }
  int textCenterS(int cx, int y, const char* s, bool on = true) { return textS(cx - textWidthS(s) / 2, y, s, on); }
  int textRightS(int right, int y, const char* s, bool on = true) { return textS(right - textWidthS(s), y, s, on); }

  // ---- proportional fonts (m18_oled_fonts.h); y = top of the font's line box
  static const OledGlyphInfo& glyph(const OledFont& f, const char*& s) {
    int i = oledGlyph(s);
    if (i >= f.count || (!f.glyphs[i].adv && i)) i = '?' - 0x20 < f.count && f.glyphs['?' - 0x20].adv ? '?' - 0x20 : 0;
    return f.glyphs[i];
  }
  static int textWidth(const OledFont& f, const char* s) {
    int w = 0, end = 0;
    while (*s) { const OledGlyphInfo& g = glyph(f, s); end = w + g.xo + g.w; w += g.adv; }
    return end > 0 ? end : w;
  }
  int text(const OledFont& f, int x, int y, const char* s, bool on = true) {
    const int nb = (f.h + 7) / 8;
    while (*s) {
      const OledGlyphInfo& g = glyph(f, s);
      const uint8_t* d = f.data + g.off;
      for (int c = 0; c < g.w; c++, d += nb)
        for (int r = 0; r < f.h; r++)
          if (d[r >> 3] >> (r & 7) & 1) pixel(x + g.xo + c, y + r, on);
      x += g.adv;
    }
    return x;
  }
  int textCenter(const OledFont& f, int cx, int y, const char* s, bool on = true) {
    return text(f, cx - textWidth(f, s) / 2, y, s, on);
  }
  int textRight(const OledFont& f, int right, int y, const char* s, bool on = true) {
    return text(f, right - textWidth(f, s), y, s, on);
  }

  // ---- shapes
  // Pixel-art corner insets for radius 1..4 (row 0 = outermost row).
  static int cornerInset(int r, int row) {
    static const uint8_t T[4][4] = {{1, 0, 0, 0}, {2, 1, 0, 0}, {3, 1, 1, 0}, {4, 2, 1, 1}};
    if (r <= 0 || row >= r) return 0;
    return T[(r > 4 ? 4 : r) - 1][row];
  }
  void roundRect(int x, int y, int w, int h, int r, bool fill, bool on = true) {
    if (w <= 0 || h <= 0) return;
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    for (int j = 0; j < h; j++) {
      int in = cornerInset(r, j < h - 1 - j ? j : h - 1 - j);
      for (int i = x + in; i < x + w - in; i++) pixel(i, y + j, on);
    }
    if (!fill && w > 2 && h > 2) roundRect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, true, !on);
  }
  void fillCircle(float cx, float cy, float r, bool on = true) {
    for (int y = (int)floorf(cy - r); y <= (int)ceilf(cy + r); y++)
      for (int x = (int)floorf(cx - r); x <= (int)ceilf(cx + r); x++) {
        float dx = x - cx, dy = y - cy;
        if (dx * dx + dy * dy <= r * r) pixel(x, y, on);
      }
  }
  // Ring around (cx, cy) between rIn and rOut. Only the part from `from` to `to` is drawn
  // (fractions of a turn, clockwise from 12 o'clock; 0..1 = whole ring). Round caps at both ends.
  void arc(float cx, float cy, float rOut, float rIn, float from, float to, bool on = true) {
    if (to - from <= 0) return;
    const float kTurn = 6.2831853f;
    bool full = to - from >= 0.999f;
    for (int y = (int)floorf(cy - rOut); y <= (int)ceilf(cy + rOut); y++)
      for (int x = (int)floorf(cx - rOut); x <= (int)ceilf(cx + rOut); x++) {
        float dx = x - cx, dy = y - cy, d2 = dx * dx + dy * dy;
        if (d2 > rOut * rOut || d2 < rIn * rIn) continue;
        if (!full) {
          float a = atan2f(dx, -dy) / kTurn;
          if (a < 0) a += 1;
          if (a < from || a > to) continue;
        }
        pixel(x, y, on);
      }
    if (full) return;
    float rm = (rOut + rIn) / 2, rc = (rOut - rIn) / 2;
    fillCircle(cx + rm * sinf(from * kTurn), cy - rm * cosf(from * kTurn), rc, on);
    fillCircle(cx + rm * sinf(to * kTurn), cy - rm * cosf(to * kTurn), rc, on);
  }
  // Every n-th degree a dot on the circle - a faint track behind an arc.
  void dottedCircle(float cx, float cy, float r, float from, float to, int stepDeg) {
    for (int d = 0; d < 360; d += stepDeg) {
      float t = d / 360.0f;
      if (t < from || t > to) continue;
      pixel((int)lroundf(cx + r * sinf(t * 6.2831853f)), (int)lroundf(cy - r * cosf(t * 6.2831853f)));
    }
  }
  // Small bitmap from text rows ('#' = lit), e.g. icons.
  void pattern(int x, int y, const char* const* rows, int n, bool on = true) {
    for (int j = 0; j < n; j++)
      for (int i = 0; rows[j][i]; i++)
        if (rows[j][i] == '#') pixel(x + i, y + j, on);
  }
  void invertRect(int x, int y, int w, int h) {
    for (int i = x; i < x + w; i++) for (int j = y; j < y + h; j++) pixel(i, j, !get(i, j));
  }
};

// ------------------------------------------------------- read-out summary
// The values of a SCAN result the display shows.
struct OledScan {
  bool valid = false;        // a read-out exists
  bool ok = false;           // it succeeded
  char model[28] = "";
  float packV = -1;          // < 0: unknown
  int health = -1;           // 0..100, < 0: unknown
  float tempC = 0;
  bool haveTemp = false;
  float cycles = -1;         // equivalent full cycles, < 0: unknown
  char status[12] = "";      // good | watch | weak | unknown
  char error[64] = "";
};

namespace oled_detail {
// Value of "key": in a flat JSON object (first occurrence). Returns nullptr if missing.
inline const char* find(const char* json, const char* key) {
  char pat[32];
  snprintf(pat, sizeof(pat), "\"%s\":", key);
  const char* p = strstr(json, pat);
  return p ? p + strlen(pat) : nullptr;
}
inline bool str(const char* json, const char* key, char* out, size_t cap) {
  const char* p = find(json, key);
  if (!p || *p != '"' || !cap) return false;
  size_t n = 0;
  for (p++; *p && *p != '"' && n + 1 < cap; p++) {
    if (*p == '\\' && p[1]) p++;
    out[n++] = *p;
  }
  out[n] = 0;
  return true;
}
inline bool num(const char* json, const char* key, float& v) {
  const char* p = find(json, key);
  if (!p || *p == 'n') return false;                       // null
  char* end;
  v = strtof(p, &end);
  return end != p;
}
}  // namespace oled_detail

inline OledScan parseOledScan(const char* json) {
  OledScan s;
  if (!json || json[0] != '{' || json[1] == '}') return s;
  const char* ok = oled_detail::find(json, "ok");
  if (!ok) return s;
  s.valid = true;
  s.ok = !strncmp(ok, "true", 4);
  if (!s.ok) {
    if (!oled_detail::str(json, "error", s.error, sizeof(s.error))) strcpy(s.error, "Akku antwortet nicht");
    return s;
  }
  oled_detail::str(json, "model", s.model, sizeof(s.model));
  oled_detail::str(json, "status", s.status, sizeof(s.status));
  float v;
  if (oled_detail::num(json, "pack_v", v)) s.packV = v;
  if (oled_detail::num(json, "health", v)) s.health = (int)(v + 0.5f);
  if (oled_detail::num(json, "temp_c", v)) { s.tempC = v; s.haveTemp = true; }
  if (oled_detail::num(json, "cycles", v)) s.cycles = v;
  return s;
}
// A failed read-out where nothing answered: no battery on the contacts.
inline bool oledNoBattery(const OledScan& s) {
  return s.valid && !s.ok && (strstr(s.error, "antwortet nicht") || strstr(s.error, "Sync"));
}

// --------------------------------------------------------------- screen
// COUNTDOWN: the bridge was just put on a battery (power-on) and reads it in a few seconds.
enum class OledMode : uint8_t { IDLE, SCANNING, PC, OTA, BOOT_HOLD, COUNTDOWN };
enum class OledWifi : uint8_t { SETUP, CONNECTING, CONNECTED, OFFLINE };

struct OledView {
  OledMode mode = OledMode::IDLE;
  int progress = 0;          // SCANNING / OTA: 0..100
  uint32_t bootHeldMs = 0;   // BOOT_HOLD
  uint32_t countdownMs = 0;  // COUNTDOWN: time left until the read-out starts
  uint32_t nowMs = 0;        // clock for animations
  OledWifi wifi = OledWifi::OFFLINE;
  int rssi = 0;              // dBm, CONNECTED
  bool ble = false;          // a phone is connected over Bluetooth
  char ip[16] = "";          // CONNECTED: own IP; SETUP: IP of the setup access point
  char apName[33] = "";      // SETUP: name of the setup access point
  OledScan scan;
  const char* verdict = nullptr;  // "good"/"watch"/"weak"/"fail" from the PC (SHOW), overrides scan.status
  int unlockS = 0;           // > 0: settings unlocked for this many seconds
  long sleepInS = -1;        // >= 0: deep sleep in this many seconds
};

namespace oled_detail {
inline const char* statusLabel(const char* st) {
  if (!strcmp(st, "good")) return "GUT";
  if (!strcmp(st, "watch")) return "MITTEL";
  if (!strcmp(st, "weak")) return "SCHWACH";
  if (!strcmp(st, "critical")) return "KRITISCH";
  if (!strcmp(st, "fail")) return "FEHLER";
  return "UNBEKANNT";                                        // read, but too little data for a rating
}
inline void fmtDecimal(char* out, size_t cap, float v, int dec, const char* unit) {
  snprintf(out, cap, "%.*f%s", dec, (double)v, unit);
  for (char* p = out; *p; p++) if (*p == '.') *p = ',';    // German decimal comma
}
// Model without the production years: "5Ah XC (2019-2021)" -> "5Ah XC".
inline void shortModel(char* out, size_t cap, const char* m) {
  snprintf(out, cap, "%s", m[0] ? m : "M18-Akku");
  char* p = strstr(out, " (");
  if (p) *p = 0;
}
// Word-wraps s (small font) into lines no wider than `width` pixels, draws at most `maxLines`.
inline int wrapS(OledCanvas& c, int x, int y, int width, const char* s, int maxLines) {
  char line[64];
  int lines = 0;
  while (*s && lines < maxLines) {
    while (*s == ' ') s++;
    const char* fit = s;
    for (const char* p = s; *p;) {              // add whole words while they fit
      const char* q = p;
      while (*q == ' ') q++;
      while (*q && *q != ' ') q++;
      size_t len = (size_t)(q - s);
      if (len >= sizeof(line)) break;
      memcpy(line, s, len);
      line[len] = 0;
      if (OledCanvas::textWidthS(line) > width) break;
      fit = p = q;
    }
    if (fit == s) {                               // a single word wider than the line: cut it
      size_t n = 0;
      for (const char* q = s; *q;) {
        const char* r = q;
        oledGlyph(r);
        if (n + (size_t)(r - q) >= sizeof(line)) break;
        memcpy(line + n, q, (size_t)(r - q));
        line[n + (r - q)] = 0;
        if (OledCanvas::textWidthS(line) > width) break;
        n += (size_t)(r - q);
        fit = q = r;
      }
      if (fit == s) oledGlyph(fit);
    }
    size_t len = (size_t)(fit - s);
    if (len >= sizeof(line)) len = sizeof(line) - 1;
    memcpy(line, s, len);
    line[len] = 0;
    c.textS(x, y + lines * 10, line);
    lines++;
    s = fit;
  }
  return lines;
}

static const char* const ICON_BT[] = {
  "..#..", "..##.", "#.#.#", ".###.", "..#..", ".###.", "#.#.#", "..##.", "..#.."};
static const char* const ICON_LOCK_OPEN[] = {
  "...###", "..#...", "..#...", "######", "######", "##..##", "######", "######"};

// Wi-Fi / Bluetooth / unlocked symbols, right-aligned at `right` (9 px high); returns the x left of them.
inline int statusIcons(OledCanvas& c, int right, int y, const OledView& v) {
  int x = right;
  if (v.wifi == OledWifi::CONNECTED || v.wifi == OledWifi::CONNECTING) {
    int bars = v.wifi == OledWifi::CONNECTING ? (int)(v.nowMs / 300 % 5)
             : v.rssi >= -60 ? 4 : v.rssi >= -70 ? 3 : v.rssi >= -80 ? 2 : 1;
    x -= 11;
    for (int i = 0; i < 4; i++) {
      int h = 3 + i * 2;
      if (i < bars) c.fillRect(x + i * 3, y + 9 - h, 2, h);
      else c.fillRect(x + i * 3, y + 8, 2, 1);
    }
    x -= 5;
  } else if (v.wifi == OledWifi::SETUP) {
    x -= 15;
    c.roundRect(x, y, 15, 9, 2, true);
    c.textS(x + 3, y + 1, "AP", false);
    x -= 5;
  }
  if (v.ble) { x -= 5; c.pattern(x, y, ICON_BT, 9); x -= 5; }
  if (v.unlockS > 0) { x -= 6; c.pattern(x, y + 1, ICON_LOCK_OPEN, 8); x -= 5; }
  return x;
}

// Rounded bar with a moving stripe pattern in the filled part.
inline void progressBar(OledCanvas& c, int x, int y, int w, int h, int pct, uint32_t nowMs) {
  pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
  c.roundRect(x, y, w, h, 3, false);
  int fw = (w - 4) * pct / 100;
  if (fw <= 0) return;
  c.roundRect(x + 2, y + 2, fw, h - 4, 2, true);
  int phase = (int)(nowMs / 70 % 8);
  for (int i = x + 2; i < x + 2 + fw; i++)
    for (int j = y + 2; j < y + h - 2; j++)
      if (((i - j - phase) % 8 + 8) % 8 < 3 && c.get(i, j)) c.pixel(i, j, false);
}

// Inverted pill at the bottom for short notices (deep sleep soon, settings unlocked).
inline bool footerNotice(OledCanvas& c, const OledView& v) {
  char b[32];
  if (v.sleepInS >= 0 && v.sleepInS <= 60) snprintf(b, sizeof(b), "Schlafe in %ld s", v.sleepInS);
  else if (v.unlockS > 0) snprintf(b, sizeof(b), "Entsperrt %d:%02d", v.unlockS / 60, v.unlockS % 60);
  else return false;
  int w = OledCanvas::textWidthS(b) + 12;
  c.fillRect(0, 52, 128, 12, false);
  c.roundRect((128 - w) / 2, 53, w, 11, 3, true);
  c.textS((128 - w) / 2 + 6, 55, b, false);
  return true;
}

// Ring that loses its arc clockwise from 12 o'clock while `elapsed` goes 0 -> 1, number inside.
// Sized for the blue zone (rows 16-63): centred on row 40, outer radius 23.
inline void countdownRing(OledCanvas& c, int cx, float elapsed, const char* num) {
  if (elapsed < 0) elapsed = 0;
  if (elapsed > 1) elapsed = 1;
  const float x = cx + 0.5f, y = 40.5f;
  c.dottedCircle(x, y, 21, 0, elapsed, 12);
  c.arc(x, y, 23, 19, elapsed, 1);
  c.textCenter(OLED_BIG, cx + 1, 27, num);                    // digits: rows 27-54
}

// Title in the top band: 16 px font, capitals on rows 2-12, descenders down to row 15.
inline void title(OledCanvas& c, const char* s) { c.text(OLED_MID, 0, -1, s); }
}  // namespace oled_detail

// Many 0.96" modules are two-coloured: rows 0-15 yellow, rows 16-63 blue, with a small gap
// between. Every screen keeps its header (title, score) in rows 0-15 and nothing crosses row 15/16.
static const int OLED_BAND = 16;

inline void renderOled(OledCanvas& c, const OledView& v) {
  using namespace oled_detail;
  char b[48];
  c.clear();

  switch (v.mode) {
    case OledMode::COUNTDOWN: {
      uint32_t left = v.countdownMs;
      unsigned sec = (unsigned)((left + 999) / 1000);
      float elapsed = left ? 1.0f - (float)((left - 1) % 1000 + 1) / 1000.0f : 1.0f;
      snprintf(b, sizeof(b), "%u", sec);
      title(c, "Akku auslesen");
      countdownRing(c, 30, elapsed, b);
      c.textS(58, 26, "Abbrechen:");
      c.textS(58, 36, "BOOT drücken");
      statusIcons(c, 128, 54, v);
      return;
    }
    case OledMode::BOOT_HOLD: {
      title(c, "WLAN löschen?");
      if (v.bootHeldMs >= 5000) {
        c.textCenter(OLED_MID, 64, 26, "Wird gelöscht …");
        return;
      }
      snprintf(b, sizeof(b), "%u", (unsigned)((5000 - v.bootHeldMs + 999) / 1000));
      countdownRing(c, 30, v.bootHeldMs / 5000.0f, b);
      c.textS(58, 31, "Loslassen =");
      c.textS(58, 41, "abbrechen");
      return;
    }
    case OledMode::OTA:
      title(c, "Firmware-Update");
      progressBar(c, 0, 24, 128, 14, v.progress, v.nowMs);
      snprintf(b, sizeof(b), "%d %%  -  nicht ausstecken", v.progress < 0 ? 0 : v.progress > 100 ? 100 : v.progress);
      c.textCenterS(64, 48, b);
      return;
    case OledMode::PC: {
      title(c, "PC-Modus");
      statusIcons(c, 128, 3, v);
      c.textS(0, 24, "Der PC liest den Akku");
      c.textS(0, 34, "über USB");
      int dots = (int)(v.nowMs / 400 % 4);
      for (int i = 0; i < dots; i++) c.roundRect(2 + i * 8, 52, 4, 4, 1, true);
      return;
    }
    case OledMode::SCANNING: {
      int p = v.progress < 0 ? 0 : v.progress > 100 ? 100 : v.progress;
      title(c, "Lese Akku");
      statusIcons(c, 128, 3, v);
      snprintf(b, sizeof(b), "%d", p);
      int w = OledCanvas::textWidth(OLED_BIG, b) + 3 + OledCanvas::textWidth(OLED_MID, "%");
      int x = c.text(OLED_BIG, (128 - w) / 2, 18, b);         // digits: rows 18-45
      c.text(OLED_MID, x + 2, 32, "%");
      progressBar(c, 0, 50, 128, 14, p, v.nowMs);
      return;
    }
    default: break;
  }

  if (!v.scan.valid) {                                       // nothing read yet
    title(c, "Akkuscan");
    statusIcons(c, 128, 3, v);
    c.roundRect(2, 22, 28, 17, 3, false);                    // battery with three bars
    c.roundRect(30, 26, 3, 9, 1, true);
    for (int i = 0; i < 3; i++) c.roundRect(6 + i * 8, 26, 6, 9, 1, true);
    c.text(OLED_MID, 40, 15, "Bereit");
    c.textS(40, 34, "Auf Akku stecken");
    if (!footerNotice(c, v)) {
      if (v.wifi == OledWifi::SETUP && v.apName[0]) snprintf(b, sizeof(b), "WLAN %s", v.apName);
      else if (v.ip[0]) snprintf(b, sizeof(b), "%s", v.ip);
      else b[0] = 0;
      c.textS(0, 56, b);
    }
    return;
  }

  if (!v.scan.ok) {                                          // last read-out failed
    bool none = oledNoBattery(v.scan);
    c.fillCircle(7.5f, 7.5f, 7.6f);                          // "!" in a filled circle, rows 0-15
    c.fillRect(7, 3, 2, 6, false);
    c.fillRect(7, 11, 2, 2, false);
    c.text(OLED_MID, 20, -1, none ? "Kein Akku" : "Lesefehler");
    bool foot = footerNotice(c, v);
    if (none) wrapS(c, 0, 22, 128, "Brücke richtig auf den Akku stecken.", 2);
    else wrapS(c, 0, 20, 128, v.scan.error, foot ? 3 : 4);
    return;
  }

  // read-out. Top band: points and verdict. Below: model, voltage, temperature, cycles, 10 dots.
  const char* st = v.verdict ? v.verdict : v.scan.status;
  if (v.scan.health >= 0) snprintf(b, sizeof(b), "%d", v.scan.health);
  else snprintf(b, sizeof(b), "--");
  int x = c.text(OLED_NUM, 0, 0, b);                         // digits: rows 0-15
  if (v.scan.health >= 0) x = c.textS(x + 1, 9, "/100");     // "36/100": short enough for a big badge

  const char* label = statusLabel(st);                       // badge fills the rest of the band
  int bx = x + 4, bw = 128 - bx;
  c.roundRect(bx, 0, bw, OLED_BAND, 3, true);
  if (OledCanvas::textWidth(OLED_MID, label) + 4 <= bw) c.textCenter(OLED_MID, bx + bw / 2 + 1, -1, label, false);
  else c.textCenterS(bx + bw / 2, 4, label, false);

  shortModel(b, sizeof(b), v.scan.model);                    // model | temperature
  c.text(OLED_MID, 0, 17, b);                                // capitals: rows 20-30
  if (v.scan.haveTemp) {
    fmtDecimal(b, sizeof(b), v.scan.tempC, 0, " °C");
    c.textRightS(128, 24, b);
  }
  if (v.scan.packV >= 0) fmtDecimal(b, sizeof(b), v.scan.packV, 1, " V");   // voltage | cycles
  else snprintf(b, sizeof(b), "-- V");
  c.textS(0, 38, b);
  if (v.scan.cycles >= 0) {
    snprintf(b, sizeof(b), "%.0f Zyklen", (double)v.scan.cycles);
    c.textRightS(128, 38, b);
  }

  if (footerNotice(c, v)) return;
  int filled = v.scan.health < 0 ? 0 : (v.scan.health + 5) / 10;
  for (int i = 0; i < 10; i++) c.roundRect(i * 13, 53, 11, 11, 3, i < filled);
}

}  // namespace m18
