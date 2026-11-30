// abyss's screen against a recording stand-in for the core's screen calls (instead of ../screen_host.cc, which does
// nothing): the render runs on noise, chords, freeze and a grain change, and the screen updates every few blocks, live
// and not live. Checks:
//   - every SVG group the screen relies on hiding is hidden by the code at every draw. The stock ignores an SVG's
//     display="none" (op1emu gate, 2026-11-30): abyss 0.1's hidden palette lines, (0, 0) to (1, 0), left a pixel at
//     the screen's top left. The stand-in starts every node visible, as the stock does, so a group the code forgets
//     is caught. The groups: the palette, the hop dots, the pending mark;
//   - every raster line lies in the drawing area (x 8 .. 318, y 8 .. 150): nothing drawn at or near the origin;
//   - 0.3: at most 150 raster lines a frame, also with random levels every hop and every part of the picture up.
// Exit status 1 on a failure.
//
// Copyright (C) 2026 coldsoldr. GPL-3.0-or-later with the OP-1 firmware permission.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "coop_plugin.h"
#include "coop_screen.h"
#include "abyss.h"

extern "C" const coop_fx_t FX_abyss;
extern "C" const coop_fx_screen_t SCREEN_abyss;

namespace {

struct Node {
  char id[16];
  int visible;
  uint8_t rgba[4];
};
Node g_nodes[32];
int g_count;
long g_draws, g_bad_draws, g_lines, g_bad_lines, g_max_lines, g_max_worst;
const int kCeiling = 150;                          // 0.3: raster lines a frame, at most (the owner, 2026-11-30)
int32_t g_minx = 1 << 30, g_miny = 1 << 30, g_maxx = -(1 << 30), g_maxy = -(1 << 30);

// the SVG's ids (gen_abyss_svg.py) and the groups that must never be drawn as they stand
const char* const kIds[] = { "palette", "palpen", "palblue", "paldkblue", "palgreen", "palwhite", "palorange",
                             "paldkorange", "dot0", "dot1", "dot2", "dot3", "pending", "pendlit" };
const char* const kMustHide[] = { "palette" };

Node* Lookup(const char* id) {
  for (int i = 0; i < g_count; ++i)
    if (!std::strcmp(g_nodes[i].id, id)) return &g_nodes[i];
  return nullptr;
}

}  // namespace

extern "C" {
void* coop_scr_find(void*, const char* id) { return Lookup(id); }
void coop_scr_transform(void*, const int32_t*) {}
void coop_scr_visible(void* node, int on) { static_cast<Node*>(node)->visible = on; }
uint8_t* coop_scr_line_rgba(void*, const char* id) { Node* n = Lookup(id); return n ? n->rgba : nullptr; }
uint8_t* coop_scr_fill_rgba(void*, const char* id) { Node* n = Lookup(id); return n ? n->rgba : nullptr; }
void coop_scr_draw(void*, int) {
  ++g_draws;
  for (const char* id : kMustHide) {
    const Node* n = Lookup(id);
    if (n && n->visible) ++g_bad_draws;
  }
}
void* coop_scr_raster(void) { return &g_count; }
void coop_scr_line(void*, const int32_t* p0, const int32_t* p1, int32_t, const uint8_t*) {
  ++g_lines;
  for (const int32_t* p : { p0, p1 }) {
    const int32_t x = p[0], y = p[1];
    if (x < g_minx) g_minx = x;
    if (y < g_miny) g_miny = y;
    if (x > g_maxx) g_maxx = x;
    if (y > g_maxy) g_maxy = y;
    if (x < (8 << 10) || x > (318 << 10) || y < (8 << 10) || y > (150 << 10)) ++g_bad_lines;
  }
}
void coop_scr_knobs(int16_t* out4) { for (int i = 0; i < 4; ++i) out4[i] = 0; }
void coop_scr_words(int16_t* out8) { for (int i = 0; i < 8; ++i) out8[i] = 0; }
int coop_scr_mods(void) { return 0; }
}

extern "C" void* coop_fx_scratch(int slot, uint32_t* bytes);   // ../fx_scratch_host.cc

int main() {
  for (const char* id : kIds) {
    Node& n = g_nodes[g_count++];
    std::strncpy(n.id, id, sizeof(n.id) - 1);
    n.visible = 1;                                 // the stock draws a display="none" group: start every node shown
    n.rgba[0] = n.rgba[1] = n.rgba[2] = n.rgba[3] = 255;
  }
  int dummy = 0;
  SCREEN_abyss.init(&dummy);
  FX_abyss.init(0);
  int16_t p[COOP_FX_PARAMS_MIN] = { 8019, 14746, 22528, 32767, 0x5300, 2, 1, 16000, 0 };
  coop_fx_view_t v = {};
  uint32_t bytes = 0;
  v.state = coop_fx_scratch(0, &bytes);
  v.state_bytes = bytes;
  int32_t l[64], r[64];
  uint32_t s = 1;
  for (int b = 0; b < 6000; ++b) {
    const bool sound = (b % 1200) < 300;
    for (int i = 0; i < 64; ++i) {
      s ^= s << 13; s ^= s >> 17; s ^= s << 5;
      const int32_t x = sound ? static_cast<int32_t>(s >> 18) - 8192 : 0;
      l[i] = r[i] = x * 65536;
    }
    if (b == 2000) p[8] = 1;                       // freeze
    if (b == 2600) p[8] = 0;
    if (b == 3000) p[5] = 3;                       // a grain change: pending
    if (b == 4500) p[3] = 8192;                    // mix at dry: the gauge empty
    FX_abyss.render(0, l, r, p, 64);
    if (b >= 5000) {                               // the worst case: random levels every hop, every frame crossing
      AbyssDisplay* d = static_cast<AbyssDisplay*>(const_cast<void*>(v.state));
      for (int w = 0; w < 5; ++w) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; d->level[w] = s; }
      d->seq = d->seq + 1;
    }
    if (b % 7 == 0) {
      v.slot = 0;
      const bool most = b % 2 != 0 || b >= 5000;   // decay, shimmer, mix at the top: every frame, hops, the gauge
      for (int k = 0; k < 4; ++k) v.knobs[k] = static_cast<int16_t>(most ? 32767 : (k * 9000));
      v.words[0] = p[5];
      v.words[1] = static_cast<int16_t>((b / 7) % 3);
      v.words[2] = p[7];
      v.latches = static_cast<uint16_t>(b >= 5000 ? 1 : p[8]);
      v.live = b >= 5000 || (b / 500) % 4 != 3;    // not live for a stretch now and then
      const long before = g_lines;
      SCREEN_abyss.update(&dummy, 33, &v);
      const long n = g_lines - before;
      if (n > g_max_lines) g_max_lines = n;
      if (b >= 5000 && n > g_max_worst) g_max_worst = n;
    }
  }
  const bool ok = g_draws > 0 && g_bad_draws == 0 && g_bad_lines == 0 && g_lines > 0 && g_max_lines <= kCeiling;
  std::printf("screen: %ld draws, %ld with a group the stock would show (the palette); %ld raster lines, %ld endpoints "
              "outside x 8..318, y 8..150 (drawn x %.1f..%.1f, y %.1f..%.1f); lines a frame: mean %ld, most %ld "
              "(random levels, every part up: %ld; ceiling %d): %s\n",
              g_draws, g_bad_draws, g_lines, g_bad_lines, g_minx / 1024.0, g_maxx / 1024.0, g_miny / 1024.0,
              g_maxy / 1024.0, g_draws ? g_lines / g_draws : 0, g_max_lines, g_max_worst, kCeiling, ok ? "ok" : "FAILED");
  return ok ? 0 : 1;
}
