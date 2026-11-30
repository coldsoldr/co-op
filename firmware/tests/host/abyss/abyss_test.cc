// abyss's host test (plugins/abyss). One source, built two ways (Makefile):
//   host         the plugin with the C kernels: the measurements and checks below, and a digest of a fixed script
//   bfin -msim   the plugin as the OP-1 runs it (abyss_bfin.S, spectral_bfin.S, halfband_bfin.S) in bfin-elf-run: the
//                same script's digest (it must equal the host's: the assembly and the C give the same bits) and the
//                render's cycles a block at every grain and through the transitions (the simulator's CYCLES: no cache
//                or SDRAM stalls); 0.3's targets: mean <= 8 k, max <= 14 k
//
// The checks (host):
//   decay     noise in, then silence, at three decay settings (tone at the top: no damping in the band, no shimmer,
//             full wet): the measured RT60 (the slope of the output's level from -5 to -35 dB) within 15 % of the knob
//   level     steady noise at full wet: the wet level against the dry, both sides (in-band noise, low-passed at
//             1.5 kHz, within 3 dB: the 0.3 tail ends near 5 kHz; white noise reported); and the mean of the two sides
//             (what a mono position plays) against one side, at least -3.6 dB (uncorrelated sides: -3 dB; 0.3: the
//             right side is the left's frame half a period on)
//   freeze    the tail held while frozen (its level steady over 6 s, noise still playing for the first 3 s), then
//             decaying once released
//   grain     every grain change with noise playing: the old tail fades (no step), pending while rebuilding, the new
//             grain plays at the same level; no sample out of range
//   words     every control word: the value the render reads, its clamp, the screen's flags
//   silence   silence after a tail: the output exactly zero once the tail is gone, and the render idle
//   slots     four positions at once (0, 1, 3, 4) with different signals and settings: each the same as alone
//   scratch   tests/host/fx_scratch_host.cc's e8 check (dirty buffers, two positions, a restart)
//   screen    the waterfall's horizon hides a back frame behind a taller front one, and a flat front frame shows it
// Exit status 1 when a check fails.

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "coop_plugin.h"
#include "abyss.h"

extern "C" const coop_fx_t FX_abyss;
extern "C" long coop_fx_scratch_check(const coop_fx_t* fx, const int16_t* params, long blocks);
extern "C" void* coop_fx_scratch(int slot, uint32_t* bytes);
extern "C" int abyss_test_mode(int slot);
extern "C" int abyss_test_pending(int slot);
extern "C" unsigned abyss_test_state_bytes(void);
extern "C" void abyss_test_controls(int slot, int* out8);
extern "C" int abyss_test_grain_built(int slot);
extern "C" int abyss_test_frame_lines(const unsigned char* front_lv, const unsigned char* back_lv);
extern "C" int abyss_test_hop_blocks(int grain);

#if !defined(__bfin__)
#include <cmath>
#endif

namespace {

const int kBlock = 64;
const int kRate = 44100;
const int16_t kLo[4] = { 64, 0, 0, 8192 };
const int16_t kHi[4] = { 14528, 24576, 22528, 32767 };
const int kModeIdle = 3;

// a turn's Q15 value -> the word the core hands render (the filter type's range units)
int16_t Word(int k, int32_t q15) { return static_cast<int16_t>(kLo[k] + (q15 * (kHi[k] - kLo[k]) + 16383) / 32767); }

struct Params {
  int16_t p[COOP_FX_PARAMS_MIN];
  Params() {
    std::memset(p, 0, sizeof(p));
    p[0] = Word(0, 18022);   // decay 0.55: RT 2.5 s
    p[1] = Word(1, 19661);   // tone 0.6
    p[2] = Word(2, 9830);    // shimmer 0.3
    p[3] = Word(3, 14746);   // mix 0.45
    p[4] = 0x5300;
    p[5] = 2;                // grain 80 ms
    p[6] = 0;                // interval oct
    p[7] = 0;                // drift 0
    p[8] = 0;
  }
};

struct Noise {
  uint32_t s;
  explicit Noise(uint32_t seed) : s(seed ? seed : 1) {}
  int32_t Next(int32_t amp) {   // uniform in [-amp, amp]
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return static_cast<int32_t>((static_cast<int64_t>(s >> 8) * (2 * amp + 1)) >> 24) - amp;
  }
};

// a block of noise (amp in int16 units), L = R when mono, as the Q31 bus
void NoiseBlock(Noise& n, int32_t amp, bool mono, int32_t* l, int32_t* r) {
  for (int i = 0; i < kBlock; ++i) {
    const int32_t a = n.Next(amp);
    const int32_t b = mono ? a : n.Next(amp);
    l[i] = a * 65536;
    r[i] = b * 65536;
  }
}

void Silence(int32_t* l, int32_t* r) {
  for (int i = 0; i < kBlock; ++i) l[i] = r[i] = 0;
}

uint32_t Fnv(uint32_t h, const int32_t* l, const int32_t* r) {
  for (int i = 0; i < kBlock; ++i) {
    h = (h ^ static_cast<uint32_t>(l[i])) * 16777619u;
    h = (h ^ static_cast<uint32_t>(r[i])) * 16777619u;
  }
  return h;
}

int g_fail = 0;
#define CHECK(cond, ...) do { if (!(cond)) { std::printf("FAIL: " __VA_ARGS__); std::printf("\n"); ++g_fail; } } while (0)

// The digest script: every grain, noise, shimmer, drift, freeze, silence long enough to go idle, a wake.
uint32_t Digest() {
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  Noise nz(777);
  int32_t l[kBlock], r[kBlock];
  uint32_t h = 2166136261u;
  for (int g = 0; g < 4; ++g) {
    P.p[5] = static_cast<int16_t>(g);
    P.p[2] = Word(2, g * 9000);
    P.p[7] = static_cast<int16_t>(g * 8000);
    P.p[6] = static_cast<int16_t>(g % 3);
    for (int b = 0; b < 400; ++b) {
      P.p[8] = (b >= 250 && b < 320) ? 1 : 0;
      if (b < 200) NoiseBlock(nz, 8000, (g & 1) != 0, l, r); else Silence(l, r);
      FX_abyss.render(0, l, r, P.p, kBlock);
      h = Fnv(h, l, r);
    }
  }
  P.p[0] = Word(0, 0);   // the shortest decay: idle soon
  for (int b = 0; b < 1200; ++b) {
    Silence(l, r);
    if (b == 1000) NoiseBlock(nz, 4000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
    h = Fnv(h, l, r);
  }
  return h;
}

#if !defined(__bfin__)

double Db(double p) { return p > 0 ? 10.0 * std::log10(p) : -300.0; }

// RT60 from noise then silence, mono noise at amp, the knob at decay q15; RT target from the knob law
double MeasureRt(int32_t decay_q15, int grain, double* target) {
  FX_abyss.init(0);
  Params P;
  P.p[0] = Word(0, decay_q15);
  P.p[1] = Word(1, 32767);   // tone at the top: the corner above the band
  P.p[2] = 0;                // no shimmer
  P.p[3] = Word(3, 32767);   // full wet
  P.p[5] = static_cast<int16_t>(grain);
  int ctl[8];
  int32_t l[kBlock], r[kBlock];
  Noise nz(1234);
  const double rt = 0.2 * std::pow(100.0, 0);   // placeholder, set below
  (void)rt;
  const int feed = (3 + static_cast<int>(0.2 * std::pow(100.0, decay_q15 / 32767.0))) * kRate / kBlock;
  for (int b = 0; b < feed; ++b) {
    NoiseBlock(nz, 8000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
  }
  abyss_test_controls(0, ctl);
  *target = 0.2 * std::pow(100.0, ctl[0] / 32767.0);
  // the tail: 50 ms windows of output power
  const int win = 35;   // blocks (50.8 ms)
  const int nwin = static_cast<int>(*target * 1.2 / (win * kBlock / double(kRate))) + 8;
  double t[2000], lv[2000];
  int n = 0;
  for (int w = 0; w < nwin && n < 2000; ++w) {
    double p = 0;
    for (int b = 0; b < win; ++b) {
      Silence(l, r);
      FX_abyss.render(0, l, r, P.p, kBlock);
      for (int i = 0; i < kBlock; ++i) {
        const double a = l[i] / 65536.0, c = r[i] / 65536.0;
        p += a * a + c * c;
      }
    }
    t[n] = (w + 0.5) * win * kBlock / double(kRate);
    lv[n] = Db(p / (2.0 * win * kBlock));
    ++n;
  }
  // the start: the loudest of the first windows; fit from -5 to -35 dB under it
  double top = -300;
  for (int i = 0; i < 6 && i < n; ++i) if (lv[i] > top) top = lv[i];
  double sx = 0, sy = 0, sxx = 0, sxy = 0;
  int m = 0;
  for (int i = 0; i < n; ++i) {
    if (lv[i] <= top - 5 && lv[i] >= top - 35) {
      sx += t[i]; sy += lv[i]; sxx += t[i] * t[i]; sxy += t[i] * lv[i]; ++m;
    }
  }
  if (m < 3) return -1;
  const double slope = (m * sxy - sx * sy) / (m * sxx - sx * sx);
  return -60.0 / slope;
}

// steady noise at full wet: returns dry, wet L, wet R, and mono-mean powers (int16 units^2)
void MeasureLevel(bool mono_in, int32_t shim_q15, int32_t decay_q15, int grain, bool lp, double* dry, double* wl, double* wr,
                  double* mean) {
  FX_abyss.init(0);
  Params P;
  P.p[0] = Word(0, decay_q15);
  P.p[1] = Word(1, 32767);
  P.p[2] = Word(2, shim_q15);
  P.p[3] = Word(3, 32767);
  P.p[5] = static_cast<int16_t>(grain);
  int32_t l[kBlock], r[kBlock];
  Noise nz(99);
  const double rt = 0.2 * std::pow(100.0, decay_q15 / 32767.0);
  const int settle = static_cast<int>((2.0 + 1.5 * rt) * kRate / kBlock);
  const int meas = 12 * kRate / kBlock;
  double pd = 0, pl = 0, pr = 0, pm = 0, lp1 = 0, lp2 = 0;
  for (int b = 0; b < settle + meas; ++b) {
    NoiseBlock(nz, 10000, mono_in, l, r);
    if (lp) {                                  /* 2 x one-pole at 3 kHz, gain made up to keep the level near */
      for (int i = 0; i < kBlock; ++i) {
        lp1 += 0.192 * ((l[i] >> 16) * 3.0 - lp1);
        lp2 += 0.192 * (lp1 - lp2);
        l[i] = r[i] = static_cast<int32_t>(lp2) * 65536;
      }
    }
    double d = 0;
    for (int i = 0; i < kBlock; ++i) {
      const double a = l[i] / 65536.0, c = r[i] / 65536.0;
      d += 0.5 * (a * a + c * c);
    }
    FX_abyss.render(0, l, r, P.p, kBlock);
    if (b < settle) continue;
    pd += d;
    for (int i = 0; i < kBlock; ++i) {
      const double a = l[i] / 65536.0, c = r[i] / 65536.0;
      pl += a * a;
      pr += c * c;
      pm += 0.25 * (a + c) * (a + c);
    }
  }
  const double nsm = static_cast<double>(meas) * kBlock;
  *dry = pd / nsm;
  *wl = pl / nsm;
  *wr = pr / nsm;
  *mean = pm / nsm;
}

void TestDecay() {
  std::printf("decay (RT60 from the output's slope, -5 .. -35 dB; noise in, then silence; full wet, no damping):\n");
  const int32_t qs[3] = { 9830, 18022, 26214 };   // knob 0.3, 0.55, 0.8
  for (int g = 0; g < 4; ++g) {
    for (int k = 0; k < 3; ++k) {
      if (g != 2 && k != 1) continue;              // every grain at the middle setting, three settings at 80 ms
      double target = 0;
      const double rt = MeasureRt(qs[k], g, &target);
      const double err = rt > 0 ? 100.0 * (rt - target) / target : 999;
      std::printf("  grain %d, decay %.2f: knob %.2f s, measured %.2f s (%+.1f %%)\n", g, qs[k] / 32767.0, target, rt, err);
      CHECK(rt > 0 && std::fabs(err) <= 15.0, "decay grain %d knob %.2f s measured %.2f s", g, target, rt);
    }
  }
}

void TestLevel() {
  std::printf("level (steady noise, full wet; dB against the dry; the target is in-band noise, the tail ending near "
              "5 kHz):\n");
  struct Case { bool mono; int32_t shim, decay; int grain; const char* what; bool lp; };
  const Case cases[] = {
    { true, 0, 18022, 2, "in-band noise (2 x one-pole 1.5 kHz)", true },
    { true, 9830, 18022, 2, "in-band noise, shimmer 0.3", true },
    { true, 0, 4000, 2, "in-band noise, decay 0.12 (0.35 s)", true },
    { true, 0, 30000, 2, "in-band noise, decay 0.92 (13 s)", true },
    { true, 0, 18022, 0, "in-band noise, grain 40 ms", true },
    { true, 0, 18022, 3, "in-band noise, grain 80 ms", true },
    { true, 0, 18022, 2, "white noise, the same both sides" },
    { false, 0, 18022, 2, "white noise, L and R independent" },
  };
  for (const Case& c : cases) {
    double dry, wl, wr, mean;
    MeasureLevel(c.mono, c.shim, c.decay, c.grain, c.lp, &dry, &wl, &wr, &mean);
    const double dl = Db(wl / dry), dr = Db(wr / dry), dm = Db(mean / (0.5 * (wl + wr)));
    std::printf("  %-42s wet L %+.2f dB, R %+.2f dB; mean of L and R against one side %+.2f dB\n", c.what, dl, dr, dm);
    if (c.lp)   /* 0.3: the target is in-band noise (the tail ends near 5 kHz: white noise loses its top octaves) */
      CHECK(std::fabs(dl) <= 3.0 && std::fabs(dr) <= 3.0, "level %s: L %+.2f R %+.2f", c.what, dl, dr);
    CHECK(dm >= -3.6, "mono mean %s: %+.2f dB", c.what, dm);
  }
}

void TestFreeze() {
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  P.p[2] = Word(2, 16000);   // shimmer on: freeze must stop it
  int32_t l[kBlock], r[kBlock];
  Noise nz(5);
  for (int b = 0; b < 3 * kRate / kBlock; ++b) {
    NoiseBlock(nz, 8000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
  }
  P.p[8] = 1;
  const int sec = kRate / kBlock;
  double lv[12];
  for (int s = 0; s < 12; ++s) {
    double p = 0;
    for (int b = 0; b < sec / 2; ++b) {
      if (s < 6) NoiseBlock(nz, 8000 + 6000 * (s & 1), true, l, r); else Silence(l, r);   // louder input: ignored
      FX_abyss.render(0, l, r, P.p, kBlock);
      for (int i = 0; i < kBlock; ++i) p += (l[i] / 65536.0) * (l[i] / 65536.0) + (r[i] / 65536.0) * (r[i] / 65536.0);
    }
    lv[s] = Db(p / (sec / 2 * kBlock * 2));
  }
  double lo = 300, hi = -300;
  for (int s = 1; s < 12; ++s) { if (lv[s] < lo) lo = lv[s]; if (lv[s] > hi) hi = lv[s]; }
  std::printf("freeze: the held tail's level over 5.5 s (0.5 s windows, input playing louder for the first 2.5 s, then "
              "silence): %.2f .. %.2f dB (spread %.2f dB)\n", lo, hi, hi - lo);
  CHECK(hi - lo < 1.0, "freeze level spread %.2f dB", hi - lo);
  void* st = coop_fx_scratch(0, nullptr);
  const AbyssDisplay* d = static_cast<const AbyssDisplay*>(st);
  CHECK((d->flags & ABYSS_F_FROZEN) != 0, "freeze flag not published");
  P.p[8] = 0;   // released: it decays again (RT 2.5 s: 3 s takes about 72 dB off)
  double p = 0;
  for (int b = 0; b < 3 * sec; ++b) {
    Silence(l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
    if (b >= 3 * sec - sec / 4)
      for (int i = 0; i < kBlock; ++i) p += (l[i] / 65536.0) * (l[i] / 65536.0) + (r[i] / 65536.0) * (r[i] / 65536.0);
  }
  const double after = Db(p / (sec / 4 * kBlock * 2));
  std::printf("  released: 3 s later %.1f dB (held %.1f dB)\n", after, hi);
  CHECK(after < hi - 40, "freeze release: %.1f dB", after);
}

void TestGrain() {
  std::printf("grain changes with noise playing (full wet):\n");
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  int32_t l[kBlock], r[kBlock];
  Noise nz(8);
  const int sec = kRate / kBlock;
  int seq[] = { 2, 0, 1, 3, 2, 3, 0 };
  int cur = 2;
  P.p[5] = 2;
  for (int b = 0; b < 3 * sec; ++b) {
    NoiseBlock(nz, 8000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
  }
  for (int k = 1; k < 7; ++k) {
    // steady before: the largest step between output samples and the level
    double step_before = 0, p_before = 0;
    int32_t prev = 0;
    for (int b = 0; b < sec / 2; ++b) {
      NoiseBlock(nz, 8000, true, l, r);
      FX_abyss.render(0, l, r, P.p, kBlock);
      for (int i = 0; i < kBlock; ++i) {
        const int32_t v = l[i] >> 16;
        if (b || i) { const double s = std::abs(v - prev); if (s > step_before) step_before = s; }
        prev = v;
        p_before += double(v) * v;
      }
    }
    cur = seq[k];
    P.p[5] = static_cast<int16_t>(cur);
    int pending_blocks = 0, built = -1;
    double step_switch = 0, maxabs = 0;
    for (int b = 0; b < sec / 2; ++b) {
      NoiseBlock(nz, 8000, true, l, r);
      FX_abyss.render(0, l, r, P.p, kBlock);
      if (abyss_test_pending(0)) ++pending_blocks;
      for (int i = 0; i < kBlock; ++i) {
        const int32_t v = l[i] >> 16;
        const double s = std::abs(v - prev);
        if (s > step_switch) step_switch = s;
        if (std::abs(v) > maxabs) maxabs = std::abs(v);
        prev = v;
      }
    }
    built = abyss_test_grain_built(0);
    double p_after = 0;
    for (int b = 0; b < sec; ++b) {
      NoiseBlock(nz, 8000, true, l, r);
      FX_abyss.render(0, l, r, P.p, kBlock);
      if (b >= sec / 2) for (int i = 0; i < kBlock; ++i) p_after += double(l[i] >> 16) * (l[i] >> 16);
      for (int i = 0; i < kBlock; ++i) {
        const int32_t v = l[i] >> 16;
        const double s = std::abs(v - prev);
        if (s > step_switch) step_switch = s;
        prev = v;
      }
    }
    const double lvl = Db(p_after / (sec / 2 * kBlock)) - Db(p_before / (sec / 2 * kBlock));
    std::printf("  -> grain %d: pending %d blocks (%.1f ms), largest step %.0f (steady %.0f), peak %.0f, level after "
                "%+.2f dB\n", cur, pending_blocks, pending_blocks * 64000.0 / kRate, step_switch, step_before, maxabs, lvl);
    CHECK(built == cur, "grain %d not built (%d)", cur, built);
    CHECK(pending_blocks > 0 && pending_blocks < sec / 4, "grain %d pending %d blocks", cur, pending_blocks);
    CHECK(step_switch <= 1.5 * step_before, "grain %d: a step of %.0f against %.0f steady", cur, step_switch, step_before);
    CHECK(maxabs < 32000, "grain %d: peak %.0f", cur, maxabs);
    CHECK(std::fabs(lvl) < 2.0, "grain %d: level %+.2f dB", cur, lvl);
  }
}

void TestWords() {
  FX_abyss.init(1);
  Params P;
  int32_t l[kBlock], r[kBlock];
  int ctl[8];
  int bad = 0;
  // the four turns: both ends of each range, and outside them
  for (int k = 0; k < 4; ++k) {
    const int16_t vals[4] = { kLo[k], kHi[k], static_cast<int16_t>(kLo[k] - 50), 32767 };
    const int32_t want[4] = { 0, 32767, 0, 32767 };
    for (int v = 0; v < 4; ++v) {
      if (k == 0 && v == 2) continue;   // 14 is in range for no knob but... (kLo 64 - 50 = 14: below: 0)
      Params Q = P;
      Q.p[k] = vals[v];
      Silence(l, r);
      FX_abyss.render(1, l, r, Q.p, kBlock);
      abyss_test_controls(1, ctl);
      if (ctl[k] != want[v]) { ++bad; std::printf("  turn %d word %d -> %d (want %d)\n", k, vals[v], ctl[k], want[v]); }
    }
  }
  // grain 0..3 and outside; interval 0..2 and outside; drift; freeze; with the published flags
  const int16_t gw[6] = { 0, 1, 2, 3, -5, 9 }, gwant[6] = { 0, 1, 2, 3, 0, 3 };
  for (int i = 0; i < 6; ++i) {
    Params Q = P;
    Q.p[5] = gw[i];
    for (int b = 0; b < 40; ++b) { Silence(l, r); FX_abyss.render(1, l, r, Q.p, kBlock); }
    abyss_test_controls(1, ctl);
    const AbyssDisplay* d = static_cast<const AbyssDisplay*>(coop_fx_scratch(1, nullptr));
    if (ctl[4] != gwant[i] || abyss_test_grain_built(1) != gwant[i] || static_cast<int>(d->grain) != gwant[i]) {
      ++bad;
      std::printf("  grain word %d -> %d built %d shown %u\n", gw[i], ctl[4], abyss_test_grain_built(1), d->grain);
    }
  }
  const int16_t iw[5] = { 0, 1, 2, -1, 7 }, iwant[5] = { 0, 1, 2, 0, 2 };
  for (int i = 0; i < 5; ++i) {
    Params Q = P;
    Q.p[6] = iw[i];
    Silence(l, r);
    FX_abyss.render(1, l, r, Q.p, kBlock);
    abyss_test_controls(1, ctl);
    if (ctl[5] != iwant[i]) { ++bad; std::printf("  interval word %d -> %d\n", iw[i], ctl[5]); }
  }
  const int16_t dw[4] = { 0, 16384, 32767, -100 }, dwant[4] = { 0, 16384, 32767, 0 };
  for (int i = 0; i < 4; ++i) {
    Params Q = P;
    Q.p[7] = dw[i];
    Silence(l, r);
    FX_abyss.render(1, l, r, Q.p, kBlock);
    abyss_test_controls(1, ctl);
    if (ctl[6] != dwant[i]) { ++bad; std::printf("  drift word %d -> %d\n", dw[i], ctl[6]); }
  }
  for (int f = 0; f < 4; ++f) {
    Params Q = P;
    Q.p[8] = static_cast<int16_t>(f == 0 ? 0 : (f == 1 ? 1 : (f == 2 ? 2 : 3)));   // bit 0 only counts
    Silence(l, r);
    FX_abyss.render(1, l, r, Q.p, kBlock);
    abyss_test_controls(1, ctl);
    const AbyssDisplay* d = static_cast<const AbyssDisplay*>(coop_fx_scratch(1, nullptr));
    const int want = Q.p[8] & 1;
    if (ctl[7] != want || ((d->flags & ABYSS_F_FROZEN) != 0) != (want != 0)) { ++bad; std::printf("  latch %d -> %d\n", Q.p[8], ctl[7]); }
  }
  std::printf("words: every turn's ends, grain 0..3, interval 0..2, drift, the latch, and values outside: %s\n",
              bad ? "MISMATCH" : "read and clamped as declared");
  CHECK(bad == 0, "control words");
}

void TestSilence() {
  FX_abyss.init(0);
  Params P;   // the defaults: RT 2.5 s, mix 0.45
  int32_t l[kBlock], r[kBlock];
  Noise nz(3);
  const int sec = kRate / kBlock;
  for (int b = 0; b < sec; ++b) { NoiseBlock(nz, 12000, false, l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
  int last_nonzero = -1, idle_at = -1;
  for (int b = 0; b < 20 * sec; ++b) {
    Silence(l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
    for (int i = 0; i < kBlock; ++i) if (l[i] || r[i]) last_nonzero = b;
    if (idle_at < 0 && abyss_test_mode(0) == kModeIdle) idle_at = b;
  }
  std::printf("silence: the output's last non-zero sample %.2f s after the input stopped (RT 2.5 s), idle from %.2f s\n",
              (last_nonzero + 1) * 64.0 / kRate, idle_at * 64.0 / kRate);
  CHECK(last_nonzero >= 0 && last_nonzero < 12 * sec, "the tail never ended (%d)", last_nonzero);
  CHECK(idle_at >= 0 && idle_at > last_nonzero, "idle at %d, last sound %d", idle_at, last_nonzero);
  // a wake: the first loud block is processed, the tail starts again
  NoiseBlock(nz, 12000, true, l, r);
  FX_abyss.render(0, l, r, P.p, kBlock);
  CHECK(abyss_test_mode(0) != kModeIdle, "no wake");
  double p = 0;
  for (int b = 0; b < sec / 4; ++b) {
    NoiseBlock(nz, 12000, true, l, r);
    for (int i = 0; i < kBlock; ++i) l[i] = r[i] = 0;
    if (b < 4) NoiseBlock(nz, 12000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
    if (b > 20) for (int i = 0; i < kBlock; ++i) p += double(l[i] >> 16) * (l[i] >> 16);
  }
  std::printf("  woken by a 5-block burst: the tail after it %.1f dB\n", Db(p / ((sec / 4 - 21) * 64.0)));
  CHECK(p > 0, "no tail after a wake");
}

void TestSlots() {
  const int slots[4] = { 0, 1, 3, 4 };
  const int nblk = 1500;
  static uint32_t solo[4][1500];
  Params P[4];
  for (int k = 0; k < 4; ++k) {
    P[k].p[0] = Word(0, 6000 + 7000 * k);
    P[k].p[2] = Word(2, 5000 * k);
    P[k].p[3] = Word(3, 20000 + 4000 * k);
    P[k].p[5] = static_cast<int16_t>(k);
    P[k].p[6] = static_cast<int16_t>(k % 3);
    P[k].p[7] = static_cast<int16_t>(k * 6000);
  }
  int32_t l[kBlock], r[kBlock];
  for (int k = 0; k < 4; ++k) {
    FX_abyss.init(slots[k]);
    Noise nz(100 + k);
    for (int b = 0; b < nblk; ++b) {
      if (b % 400 < 150) NoiseBlock(nz, 3000 + 2000 * k, k & 1, l, r); else Silence(l, r);
      P[k].p[8] = (b % 400 > 300) ? 1 : 0;
      FX_abyss.render(slots[k], l, r, P[k].p, kBlock);
      solo[k][b] = Fnv(2166136261u, l, r);
    }
  }
  for (int k = 0; k < 4; ++k) FX_abyss.init(slots[k]);
  Noise nzs[4] = { Noise(100), Noise(101), Noise(102), Noise(103) };
  int bad = 0;
  for (int b = 0; b < nblk; ++b) {
    for (int k = 0; k < 4; ++k) {
      if (b % 400 < 150) NoiseBlock(nzs[k], 3000 + 2000 * k, k & 1, l, r); else Silence(l, r);
      P[k].p[8] = (b % 400 > 300) ? 1 : 0;
      FX_abyss.render(slots[k], l, r, P[k].p, kBlock);
      if (Fnv(2166136261u, l, r) != solo[k][b]) ++bad;
    }
  }
  std::printf("slots: positions 0, 1, 3, 4 at once, every grain, 1500 blocks each: %d blocks differ from alone\n", bad);
  CHECK(bad == 0, "slots not independent (%d)", bad);
}

void TestScreen() {
  unsigned char front[ABYSS_BANDS], back[ABYSS_BANDS], low[ABYSS_BANDS];
  for (int i = 0; i < ABYSS_BANDS; ++i) { front[i] = 255; back[i] = 100; low[i] = 0; }
  const int hidden = abyss_test_frame_lines(front, back);   // a tall front frame hides a lower back one
  const int shown = abyss_test_frame_lines(low, back);      // a flat front frame hides nothing above it
  std::printf("screen: a back frame behind a tall front one draws %d lines, behind a flat one %d\n", hidden, shown);
  CHECK(hidden <= 1 && shown >= 15, "horizon: %d / %d", hidden, shown);
}

#endif  // !__bfin__

#if defined(__bfin__)
inline uint32_t Cycles() { uint32_t c; __asm__ __volatile__("%0 = CYCLES;" : "=d"(c)); return c; }

enum { C_STEADY, C_SILENT, C_MOVING, C_FROZEN };

// cycles a block over `blocks` blocks of a scenario at one grain, after 200 blocks (the build, a tail)
void Cost(const char* what, int grain, int32_t shim_q15, int32_t drift, int kind, int blocks) {
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  P.p[5] = static_cast<int16_t>(grain);
  P.p[2] = Word(2, shim_q15);
  P.p[7] = static_cast<int16_t>(drift);
  int32_t l[kBlock], r[kBlock];
  Noise nz(42);
  for (int b = 0; b < 200; ++b) {
    NoiseBlock(nz, 8000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
  }
  if (kind == C_FROZEN) P.p[8] = 1;
  uint64_t sum = 0;
  uint32_t mx = 0;
  for (int b = 0; b < blocks; ++b) {
    if (kind == C_SILENT) Silence(l, r); else NoiseBlock(nz, 8000, true, l, r);
    if (kind == C_MOVING) {   // decay, tone and shimmer turning every block
      P.p[0] = Word(0, 8000 + (b * 97) % 20000);
      P.p[1] = Word(1, 5000 + (b * 131) % 25000);
      P.p[2] = Word(2, (b * 53) % 32767);
    }
    const uint32_t c0 = Cycles();
    FX_abyss.render(0, l, r, P.p, kBlock);
    const uint32_t c = Cycles() - c0;
    sum += c;
    if (c > mx) mx = c;
  }
  std::printf("| %-44s | %d | %lu | %lu |\n", what, grain, static_cast<unsigned long>(sum / blocks), static_cast<unsigned long>(mx));
}

// The transitions: the largest block from the change through four hops after it, the change at every block of a hop
// (so it lands on every point of the scheduler's spread), at every grain.
enum { T_SILENCE_NOISE, T_IDLE_NOISE, T_QUIET_LOUD, T_FREEZE_ON, T_FREEZE_OFF, T_KINDS };
void CostTransition(int kind) {
  static const char* const kWhat[T_KINDS] = { "silence -> noise (the tail still sounding)", "idle -> noise",
                                              "quiet tail (-60 dB in) -> loud input", "freeze on, noise playing",
                                              "freeze off, noise playing" };
  uint32_t mx = 0;
  uint64_t sum = 0;
  long n = 0;
  for (int g = 0; g < 4; ++g) {
    const int h32 = abyss_test_hop_blocks(g);
    for (int off = 0; off < h32; ++off) {
      FX_abyss.init(0);
      Params P;
      P.p[3] = Word(3, 32767);
      P.p[5] = static_cast<int16_t>(g);
      if (kind == T_IDLE_NOISE) P.p[0] = Word(0, 0);   // the shortest decay: idle soon
      int32_t l[kBlock], r[kBlock];
      Noise nz(7 + off);
      int pre = 300 + off;                             // the build, a tail, then the change at a different block of the hop
      for (int b = 0; b < pre; ++b) {
        if (kind == T_SILENCE_NOISE && b >= 200) Silence(l, r);
        else if (kind == T_QUIET_LOUD) NoiseBlock(nz, b < 100 ? 8000 : 8, true, l, r);
        else NoiseBlock(nz, 8000, true, l, r);
        if (kind == T_FREEZE_OFF) P.p[8] = 1;
        FX_abyss.render(0, l, r, P.p, kBlock);
      }
      if (kind == T_IDLE_NOISE) {
        for (int b = 0; b < 4000 && abyss_test_mode(0) != kModeIdle; ++b) { Silence(l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
        for (int b = 0; b < off; ++b) { Silence(l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
      }
      if (kind == T_FREEZE_ON) P.p[8] = 1;
      if (kind == T_FREEZE_OFF) P.p[8] = 0;
      for (int b = 0; b < 4 * h32 + 2; ++b) {
        NoiseBlock(nz, kind == T_QUIET_LOUD ? 30000 : 8000, true, l, r);
        const uint32_t c0 = Cycles();
        FX_abyss.render(0, l, r, P.p, kBlock);
        const uint32_t c = Cycles() - c0;
        sum += c;
        ++n;
        if (c > mx) mx = c;
      }
    }
  }
  std::printf("| %-44s | all | %lu | %lu |\n", kWhat[kind], static_cast<unsigned long>(sum / n), static_cast<unsigned long>(mx));
}

// grain changes with noise playing: every block from the change through the fade, the build and the new grain
void CostSwitch() {
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  int32_t l[kBlock], r[kBlock];
  Noise nz(43);
  for (int b = 0; b < 200; ++b) { NoiseBlock(nz, 8000, true, l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
  const int seq[6] = { 0, 3, 1, 2, 0, 2 };
  uint64_t sum = 0;
  uint32_t mx = 0;
  long n = 0;
  for (int k = 0; k < 6; ++k) {
    P.p[5] = static_cast<int16_t>(seq[k]);
    for (int b = 0; b < 80; ++b) {
      NoiseBlock(nz, 8000, true, l, r);
      const uint32_t c0 = Cycles();
      FX_abyss.render(0, l, r, P.p, kBlock);
      const uint32_t c = Cycles() - c0;
      sum += c;
      ++n;
      if (c > mx) mx = c;
    }
  }
  std::printf("| %-44s | all | %lu | %lu |\n", "grain changes (fade, rebuild, the new grain)", static_cast<unsigned long>(sum / n),
              static_cast<unsigned long>(mx));
}

#if defined(ABYSS_PROF)
}  // namespace
extern "C" uint32_t g_prof[16];
namespace {
// the hop's work stage by stage (abyss.cc Work, built with -DABYSS_PROF), cycles a hop, and the block's fixed parts
void Profile(int grain, int32_t shim_q15, int32_t drift) {
  static const char* const kStage[11] = { "coef", "frame", "rfft", "input", "drift", "shimmer", "tail", "levels",
                                          "synth", "irfft", "overlap-add" };
  FX_abyss.init(0);
  Params P;
  P.p[3] = Word(3, 32767);
  P.p[5] = static_cast<int16_t>(grain);
  P.p[2] = Word(2, shim_q15);
  P.p[7] = static_cast<int16_t>(drift);
  int32_t l[kBlock], r[kBlock];
  Noise nz(42);
  const int h32 = abyss_test_hop_blocks(grain), hops = 8;
  for (int b = 0; b < 200 + hops * h32; ++b) {
    if (b == 200) for (int k = 0; k < 16; ++k) g_prof[k] = 0;
    NoiseBlock(nz, 8000, true, l, r);
    FX_abyss.render(0, l, r, P.p, kBlock);
  }
  std::printf("| %d | %s |", grain, drift ? "shimmer 1, drift 1200" : "defaults");
  uint32_t w = 0;
  for (int k = 0; k < 11; ++k) {
    std::printf(" %lu |", static_cast<unsigned long>(g_prof[k] / hops));
    w += g_prof[k] / hops;
  }
  const uint32_t blocks = static_cast<uint32_t>(hops * h32);
  std::printf(" %lu | %lu / %lu / %lu / %lu |\n", static_cast<unsigned long>(w), static_cast<unsigned long>(g_prof[15] / blocks),
              static_cast<unsigned long>(g_prof[12] / blocks), static_cast<unsigned long>(g_prof[13] / blocks),
              static_cast<unsigned long>(g_prof[14] / blocks));
  (void)kStage;
}
#endif

void Idle() {
  FX_abyss.init(0);
  Params P;
  P.p[0] = Word(0, 0);
  int32_t l[kBlock], r[kBlock];
  Noise nz(42);
  for (int b = 0; b < 100; ++b) { NoiseBlock(nz, 8000, true, l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
  int b = 0;
  for (; b < 4000 && abyss_test_mode(0) != kModeIdle; ++b) { Silence(l, r); FX_abyss.render(0, l, r, P.p, kBlock); }
  uint64_t sum = 0;
  uint32_t mx = 0;
  for (int k = 0; k < 200; ++k) {
    Silence(l, r);
    const uint32_t c0 = Cycles();
    FX_abyss.render(0, l, r, P.p, kBlock);
    const uint32_t c = Cycles() - c0;
    sum += c;
    if (c > mx) mx = c;
  }
  std::printf("| %-44s | 2 | %lu | %lu |\n", "idle (silence in, the tail gone)", static_cast<unsigned long>(sum / 200),
              static_cast<unsigned long>(mx));
}
#endif

}  // namespace

int main() {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
#if defined(__bfin__)
  {   // the simulator starts with the cycle counter off (SYSCFG CCEN); the OP-1 runs it
    uint32_t syscfg;
    __asm__ __volatile__("%0 = SYSCFG;" : "=d"(syscfg));
    syscfg |= 2;
    __asm__ __volatile__("SYSCFG = %0; CSYNC;" : : "d"(syscfg));
  }
#endif
  std::printf("abyss state: %u bytes (plugin.json scratch %u)\n", abyss_test_state_bytes(), COOP_FX_SCRATCH_BYTES);
  const uint32_t digest = Digest();
  std::printf("digest %08x\n", static_cast<unsigned>(digest));
#if defined(__bfin__) && defined(ABYSS_PROF)
  std::printf("\nthe hop's work, cycles a hop by stage (full wet, noise in), and a block's fixed parts (controls / input / "
              "wet / mix):\n| grain | scenario | coef | frame | rfft | input | drift | shimmer | tail | levels | synth | "
              "irfft | overlap-add | hop | block |\n|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
  for (int g = 0; g < 4; ++g) {
    Profile(g, 9830, 0);
    Profile(g, 32767, 32767);
  }
#elif defined(__bfin__)
  std::printf("\ncycles a block, the whole render (bfin-elf-run CYCLES; full wet, noise in unless said):\n");
  std::printf("| scenario | grain | mean | max |\n|---|---|---|---|\n");
  const int hops = 12;
  for (int g = 0; g < 4; ++g) {
    const int h32 = abyss_test_hop_blocks(g);
    Cost("defaults (shimmer 0.3, no drift)", g, 9830, 0, C_STEADY, hops * h32);
    Cost("shimmer 1.0 and drift 1200 c/s", g, 32767, 32767, C_STEADY, hops * h32);
    Cost("decay, tone, shimmer turning every block", g, 9830, 0, C_MOVING, hops * h32);
    Cost("frozen, drift 1200 c/s", g, 9830, 32767, C_FROZEN, hops * h32);
    Cost("the tail alone (silence in)", g, 9830, 0, C_SILENT, hops * h32);
  }
  CostSwitch();
  for (int t = 0; t < T_KINDS; ++t) CostTransition(t);
  Idle();
#else
  TestDecay();
  TestLevel();
  TestFreeze();
  TestGrain();
  TestWords();
  TestSilence();
  TestSlots();
  TestScreen();
  Params P;
  const long scratch_bad = coop_fx_scratch_check(&FX_abyss, P.p, 3000);
  CHECK(scratch_bad == 0, "scratch check: %ld blocks differ", scratch_bad);
  std::printf("%s\n", g_fail ? "abyss: FAILED" : "abyss: all checks passed");
#endif
  return g_fail ? 1 : 0;
}
