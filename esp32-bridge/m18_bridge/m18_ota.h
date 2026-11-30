// Firmware update check of the M18 bridge: which board is an uploaded image for?
//
// Every image of this firmware contains its INFO line with "board":"<name>" (devkitc, supermini) once,
// as plain text (ESP32 app images are not compressed). The update handler feeds the uploaded chunks
// into BoardScan and refuses an image for the other board - it would boot, but with the wrong pins.
// Works for any chunk size (the marker may be split across chunks). Pure C++, tested in sim_bridge.

#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace m18 {

struct BoardScan {
  uint8_t tail[24];
  size_t tlen = 0;
  char found[16] = "";
  void reset() { tlen = 0; found[0] = 0; }
  void feed(const uint8_t* d, size_t n) {
    if (found[0] || !n) return;
    uint8_t joint[sizeof(tail) + 40];                // end of the earlier data + start of this chunk
    size_t m = n < 40 ? n : 40;
    memcpy(joint, tail, tlen);
    memcpy(joint + tlen, d, m);
    if (match(joint, tlen + m) || match(d, n)) return;
    if (n >= sizeof(tail)) { memcpy(tail, d + n - sizeof(tail), sizeof(tail)); tlen = sizeof(tail); return; }
    size_t keep = tlen + n > sizeof(tail) ? sizeof(tail) - n : tlen;   // keep the newest bytes
    memmove(tail, tail + tlen - keep, keep);
    memcpy(tail + keep, d, n);
    tlen = keep + n;
  }
  bool match(const uint8_t* d, size_t n) {
    static const char key[] = "\"board\":\"";
    const size_t k = sizeof(key) - 1;
    for (size_t i = 0; i + k < n; i++) {
      if (memcmp(d + i, key, k)) continue;
      size_t j = 0;
      while (i + k + j < n && j + 1 < sizeof(found) && d[i + k + j] >= 'a' && d[i + k + j] <= 'z') {
        found[j] = (char)d[i + k + j];
        j++;
      }
      if (j && i + k + j < n && d[i + k + j] == '"') { found[j] = 0; return true; }
      found[0] = 0;
    }
    return false;
  }
};

}  // namespace m18
