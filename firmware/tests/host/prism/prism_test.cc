// prism's host test (plugins/prism): the effect as the core calls it, measured from its output (Makefile).
//
//   prism_test all              the measurements and checks below (host; exit 1 on a failure)
//   prism_test digest OUT.raw   a fixed scenario's output, raw int16 L R (the host's C kernels or, built for the
//                               simulator, the Blackfin build with its assembly: the Makefile compares the two)
//   prism_test idle OUT.raw     the idle scenario's output (built normally and with -DPRISM_NO_IDLE: compared)
//   prism_test cycles           (simulator) the render's cycles a block at several settings, and the idle cost
//
// The checks (`all`): the band times from impulses against the formula (within a hop), the pattern / shape law over
// many settings (published times), the feedback decay a repeat (and damp), 95 % feedback and freeze stable, silence
// reached after a decay (exact zeros, the idle path engaged, then nothing for a minute), sync following a tempo
// change, time changes without a glitch, the control words round-tripping through the published display words, the
// e8 scratch check, the mono mean against stereo, five slots independent.
//
// Copyright (C) 2026 coldsoldr. GPL-3.0-or-later with the OP-1 firmware permission.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "coop_plugin.h"
#include "prism.h"

extern "C" const coop_fx_t FX_prism;
extern "C" long coop_fx_scratch_check(const coop_fx_t* fx, const int16_t* params, long blocks);   // ../fx_scratch_host.cc
extern "C" void* coop_fx_scratch(int slot, uint32_t* bytes);
extern "C" void coop_fx_scratch_dirty(int slot);
extern "C" void coop_tempo_host_set(uint32_t f32_bits);                                            // ../tempo_host.cc

#if defined(__bfin__)
// newlib's libc pulls getentropy in for the simulator build (nothing here uses it)
extern "C" int _getentropy(void*, unsigned long) { return -1; }
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {

using namespace prism;

const int kB = 64;
const int kHop44 = 2 * kHop;                       // a hop at 44.1 kHz
const int16_t kLo[4] = { 64, 0, 0, 8192 };
const int16_t kHi[4] = { 14528, 24576, 22528, 32767 };
int g_fail = 0;

void Check(bool ok, const char* what) {
  std::printf("  %s: %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++g_fail;
}

uint32_t F32(double v) { float f = static_cast<float>(v); uint32_t u; std::memcpy(&u, &f, 4); return u; }
void SetTempo(double bpm) { coop_tempo_host_set(F32(bpm)); }

// A control set in Q15 (turns) and words; Words() makes the params block the core hands over.
struct Set {
  int32_t time = 19661, shape = 22938, fb = 18022, mix = 14746;
  int32_t sync = 0, pattern = 0, damp = 9830, freeze = 0;
};

void Words(const Set& s, int16_t* p) {
  std::memset(p, 0, sizeof(int16_t) * COOP_FX_PARAMS_MIN);
  const int32_t q[4] = { s.time, s.shape, s.fb, s.mix };
  for (int i = 0; i < 4; ++i) p[i] = static_cast<int16_t>(kLo[i] + (q[i] * (kHi[i] - kLo[i]) + 16383) / 32767);
  p[4] = 0x5320;
  p[5] = static_cast<int16_t>(s.sync);
  p[6] = static_cast<int16_t>(s.pattern);
  p[7] = static_cast<int16_t>(s.damp);
  p[COOP_FX_LATCH] = static_cast<int16_t>(s.freeze ? 1 : 0);
}

// The Q15 the plugin decodes from a word (its KnobQ15).
int32_t Decode(int32_t word, int i) {
  int32_t v = (word - kLo[i]) * 32767 / (kHi[i] - kLo[i]);
  return v < 0 ? 0 : (v > 32767 ? 32767 : v);
}

const State& St(int slot) { uint32_t b; return *static_cast<const State*>(coop_fx_scratch(slot, &b)); }

// One block through the effect at `slot`.
void Block(int slot, const int16_t* inl, const int16_t* inr, int16_t* outl, int16_t* outr, const int16_t* p) {
  int32_t l[kB], r[kB];
  for (int i = 0; i < kB; ++i) { l[i] = inl[i] * 65536; r[i] = inr[i] * 65536; }
  FX_prism.render(slot, l, r, p, kB);
  for (int i = 0; i < kB; ++i) { outl[i] = static_cast<int16_t>(l[i] >> 16); outr[i] = static_cast<int16_t>(r[i] >> 16); }
}

struct Run {
  int slot = 0;
  std::vector<int16_t> l, r;                       // the output
  int16_t p[COOP_FX_PARAMS_MIN];
  void Start(int s, const Set& set) {
    slot = s;
    coop_fx_scratch_dirty(slot);
    if (FX_prism.init(slot) != 0) { std::printf("init refused\n"); std::exit(1); }
    Words(set, p);
    l.clear();
    r.clear();
  }
  void Params(const Set& set) { Words(set, p); }
  void Play(const int16_t* inl, const int16_t* inr) {
    int16_t ol[kB], orr[kB];
    Block(slot, inl, inr, ol, orr, p);
    l.insert(l.end(), ol, ol + kB);
    r.insert(r.end(), orr, orr + kB);
  }
  void Silence(int blocks) { int16_t z[kB] = { 0 }; for (int b = 0; b < blocks; ++b) Play(z, z); }
  void Impulse(int16_t amp) { int16_t x[kB] = { 0 }; x[0] = amp; Play(x, x); }
  size_t pos() const { return l.size(); }
};

uint32_t g_rng = 0x2545F491u;
int16_t Noise(int amp) {
  g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5;
  return static_cast<int16_t>((static_cast<int32_t>(g_rng >> 16) - 32768) * amp / 32768);
}

// ---- analysis (host doubles) ----

const int kA = 1024;                               // analysis frame at 44.1 kHz: bin k = the plugin's bin k
double g_hann[kA], g_cos[kA], g_sin[kA];
void AnalysisInit() {
  for (int n = 0; n < kA; ++n) {
    g_hann[n] = 0.5 - 0.5 * std::cos(2 * M_PI * n / kA);
    g_cos[n] = std::cos(2 * M_PI * n / kA);
    g_sin[n] = std::sin(2 * M_PI * n / kA);
  }
}

// |X_k| of the Hann-windowed frame at x[start .. start + 1023] (mono: (L + R) / 2 or one side).
double BinMag(const std::vector<double>& x, size_t start, int k) {
  double re = 0, im = 0;
  for (int n = 0; n < kA; ++n) {
    const double v = (start + n < x.size()) ? x[start + n] * g_hann[n] : 0.0;
    const int ph = (k * n) & (kA - 1);
    re += v * g_cos[ph];
    im -= v * g_sin[ph];
  }
  return std::sqrt(re * re + im * im);
}

std::vector<double> Side(const Run& run, int which) {   // 0 L, 1 R, 2 their sum
  std::vector<double> x(run.l.size());
  for (size_t i = 0; i < x.size(); ++i) x[i] = which == 0 ? run.l[i] : which == 1 ? run.r[i] : run.l[i] + run.r[i];
  return x;
}

int CentreBin(int b) { return static_cast<int>(std::lround(std::sqrt(static_cast<double>(kEdge[b]) * (kEdge[b + 1] - 1)))); }

// The band's level over time: frames every 32 samples from `from` to `to` (44.1 kHz); returns the time of the largest
// (the frame's centre) and its magnitude.
void PeakIn(const std::vector<double>& x, int b, long from, long to, long* at, double* mag) {
  const int k = CentreBin(b);
  *mag = -1;
  *at = from;
  for (long s = from; s <= to; s += 32) {
    if (s - kA / 2 < 0) continue;
    const double m = BinMag(x, static_cast<size_t>(s - kA / 2), k);
    if (m > *mag) { *mag = m; *at = s; }
  }
}

// The formula in doubles: band b's time in hops, before and after rounding.
double FormulaHops(const Set& s, int b, double bpm) {
  const double hop = 256.0 / 22050.0;
  double base;
  if (s.sync) {
    static const double kDiv[8] = { 1 / 32., 1 / 16., 1 / 12., 1 / 8., 1 / 6., 1 / 4., 1 / 2., 1 };
    const int i = (s.time * 7 + 16384) >> 15;
    base = kDiv[i] * 240.0 / bpm;
  } else {
    base = 0.01 * std::pow(200.0, s.time / 32768.0);
  }
  const double sh = (s.shape * 2 - 32767) / 32767.0, pat = kPattern[s.pattern][b] / 32767.0;
  double t = base * std::pow(2.0, sh * pat * 2.0);
  t = t < 0.01 ? 0.01 : (t > 2.2 ? 2.2 : t);
  return t / hop;
}

int Published(int slot, int b) {
  const uint32_t w = St(slot).disp.d[b / 2];
  return static_cast<int>((b & 1) ? (w >> 16) : (w & 0xffff));
}
int PublishedFb(int slot, int b) {
  const uint32_t w = St(slot).disp.fb[b / 2];
  return static_cast<int>((b & 1) ? (w >> 16) : (w & 0xffff));
}

double Rms(const std::vector<int16_t>& v, size_t a, size_t b) {
  double s = 0;
  for (size_t i = a; i < b && i < v.size(); ++i) s += static_cast<double>(v[i]) * v[i];
  return std::sqrt(s / static_cast<double>(b - a));
}

const int kClear = 2;                              // blocks of the clear (7,632 bytes at 4,096 a block)

// ---- the tests ----

void TestTimes() {
  std::printf("band times from impulses (feedback 0, full wet; first echo against the formula, 1 hop = 512 samples)\n");
  struct Case { const char* name; Set s; double bpm; };
  std::vector<Case> cases;
  Set s;
  s.fb = 0; s.mix = 32767; s.damp = 0;
  s.time = 19661; s.shape = 16384; cases.push_back({ "time 0.6 (240 ms), shape 0", s, 120 });
  s.shape = 32767; s.pattern = 0; cases.push_back({ "shape +1, ramp", s, 120 });
  s.shape = 0; s.pattern = 1; cases.push_back({ "shape -1, arch", s, 120 });
  s.time = 22938; s.shape = 28000; s.pattern = 2; cases.push_back({ "time 0.7, shape +0.71, zigzag", s, 120 });
  s.time = 17000; s.shape = 32767; s.pattern = 3; cases.push_back({ "time 0.52, shape +1, random", s, 120 });
  s.time = 14043; s.shape = 24576; s.pattern = 0; s.sync = 1; cases.push_back({ "sync 1/8 at 133.5 BPM, shape +0.5, ramp", s, 133.5 });
  int worst_all = 0;
  for (const Case& c : cases) {
    SetTempo(c.bpm);
    int worst = 0, worst_b = 0, mismatch = 0;
    long offs = 0;
    for (int b = 0; b < kBands; ++b) {
      // a tone burst at the band's centre bin (a 2048-sample Hann: about +-2 bins wide, so the neighbours, whose
      // times differ, see little of it), its echo's peak against the burst's centre
      Run run;
      run.Start(0, c.s);
      run.Silence(40);
      const long t0 = static_cast<long>(run.pos()) + 1024;
      const double w = 2 * M_PI * CentreBin(b) / kA;
      for (int k = 0; k < 2048 / kB; ++k) {
        int16_t x[kB];
        for (int i = 0; i < kB; ++i) {
          const int n = k * kB + i;
          x[i] = static_cast<int16_t>(20000 * (0.5 - 0.5 * std::cos(2 * M_PI * n / 2048)) * std::sin(w * n));
        }
        run.Play(x, x);
      }
      run.Silence(static_cast<int>(2.4 * 44100 / kB));
      const std::vector<double> x = Side(run, 2);
      const int d = Published(0, b);
      const int d_formula = static_cast<int>(std::lround(FormulaHops(c.s, b, c.bpm)));
      if (std::abs(d - d_formula) > 1) ++mismatch;
      const int first = d > kLatencyHops ? d : kLatencyHops;          // the first echo, hops
      long at; double mag;
      PeakIn(x, b, t0 + kHop44, t0 + static_cast<long>(2.3 * 44100), &at, &mag);
      const long err = (at - t0) - static_cast<long>(first) * kHop44;
      offs += err;
      if (std::labs(err) > std::labs(worst)) { worst = static_cast<int>(err); worst_b = b; }
    }
    if (std::abs(worst) > std::abs(worst_all)) worst_all = worst;
    std::printf("    %-44s published vs formula: %d off by > 1 hop; echo vs published: worst %+d samples (band %d), "
                "mean %+.0f\n", c.name, mismatch, worst, worst_b, offs / 24.0);
    Check(mismatch == 0 && std::abs(worst) <= kHop44, c.name);
  }
  std::printf("    worst first-echo error over all cases: %+d samples at 44.1 kHz (%.1f ms)\n", worst_all, worst_all / 44.1);
}

void TestLaw() {
  std::printf("pattern / shape law: published band times against the formula (every pattern, 17 shapes, 9 times, sync "
              "at 3 tempos)\n");
  int n = 0, off1 = 0, off2 = 0;
  for (int sync = 0; sync < 2; ++sync)
    for (int t = 0; t <= 8; ++t)
      for (int pat = 0; pat < 4; ++pat)
        for (int sh = 0; sh <= 16; ++sh)
          for (int ti = 0; ti < (sync ? 3 : 1); ++ti) {
            static const double kT[3] = { 72, 120, 174 };
            Set s;
            s.time = t * 4095; s.shape = sh * 2047 > 32767 ? 32767 : sh * 2047; s.pattern = pat; s.sync = sync;
            const double bpm = sync ? kT[ti] : 120;
            SetTempo(bpm);
            Run run;
            run.Start(1, s);
            run.Silence(kClear + 1);
            const Set dec = [&] { Set q = s; q.time = Decode(run.p[0], 0); q.shape = Decode(run.p[1], 1); return q; }();
            for (int b = 0; b < kBands; ++b) {
              const double f = FormulaHops(dec, b, bpm);
              const int d = Published(1, b);
              const double e = std::fabs(d - f);
              ++n;
              if (e > 0.5 + 1e-3) ++off1;
              if (e > 1.0) ++off2;
            }
          }
  std::printf("    %d band times: %d not the nearest whole hop (fixed-point log / exp at a rounding edge), %d off by "
              "more than a hop\n", n, off1, off2);
  Check(off2 == 0 && off1 * 100 < n, "the band times follow time, shape, pattern and sync");
  // the direction: shape above the middle makes ramp's high bands longer, below it shorter
  Set s; s.shape = 32767; s.pattern = 0;
  Run run; run.Start(1, s); run.Silence(kClear + 1);
  const int lo_up = Published(1, 0), hi_up = Published(1, 23);
  s.shape = 0; run.Start(1, s); run.Silence(kClear + 1);
  const int lo_dn = Published(1, 0), hi_dn = Published(1, 23);
  std::printf("    ramp, shape +1: band 0 %d hops, band 23 %d; shape -1: %d, %d\n", lo_up, hi_up, lo_dn, hi_dn);
  Check(hi_up > lo_up && hi_dn < lo_dn && hi_up == lo_dn, "shape's sign flips the spread; +-2 octaves at the ends");
}

// The level of band b's echoes k = 1 .. 3 (peaks around k d hops).
void Echoes(const std::vector<double>& x, long t0, int b, int d, double* m) {
  for (int k = 1; k <= 3; ++k) {
    const long c = t0 + static_cast<long>(k) * d * kHop44;
    long at;
    PeakIn(x, b, c - d * kHop44 / 2, c + d * kHop44 / 2, &at, &m[k - 1]);
  }
}

void TestFeedback() {
  std::printf("feedback decay a repeat (time 26 hops, shape 0; the echo ratios against fb_b)\n");
  for (int dampcase = 0; dampcase < 2; ++dampcase) {
    Set s;
    s.time = 21037; s.shape = 16384; s.mix = 32767;
    s.fb = 17246;                                  // 0.5 / 0.95
    s.damp = dampcase ? 32767 : 0;
    Run run;
    run.Start(0, s);
    run.Silence(40);
    const long t0 = static_cast<long>(run.pos());
    run.Impulse(30000);
    run.Silence(static_cast<int>(3.0 * 44100 / kB));
    const int d = Published(0, 0);
    const std::vector<double> x = Side(run, 2);
    double worst = 0;
    int worst_b = 0;
    for (int b = 0; b < kBands; ++b) {
      double m[3];
      Echoes(x, t0, b, d, m);
      const double want = 20 * std::log10(PublishedFb(0, b) / 32768.0);
      const double got = 20 * std::log10(m[1] / m[0]), got2 = 20 * std::log10(m[2] / m[1]);
      const double e = std::fmax(std::fabs(got - want), std::fabs(got2 - want));
      if (e > worst) { worst = e; worst_b = b; }
      if (b == 0 || b == 12 || b == 23)
        std::printf("    damp %s band %2d: fb_b %.3f (%.2f dB): echo 2/1 %.2f dB, 3/2 %.2f dB\n", dampcase ? "1" : "0", b,
                    PublishedFb(0, b) / 32768.0, want, got, got2);
    }
    std::printf("    damp %d: worst |measured - fb_b| %.2f dB (band %d)\n", dampcase, worst, worst_b);
    Check(worst < 1.0, dampcase ? "damp 1: each band decays by its fb_b (within 1 dB)" : "damp 0: every band decays by the feedback (within 1 dB)");
  }
}

void TestStability() {
  std::printf("95 %% feedback and freeze\n");
  for (int t = 0; t < 2; ++t) {
    Set s;
    s.fb = 32767; s.damp = 0; s.mix = 32767; s.shape = t ? 32767 : 16384; s.pattern = t ? 3 : 0;
    s.time = t ? 12000 : 3700;                     // 70 ms all bands / 0.2 s spread +-2 octaves
    Run run;
    run.Start(0, s);
    int16_t xl[kB], xr[kB];
    const int noise_blocks = static_cast<int>(8 * 44100 / kB);
    for (int b = 0; b < noise_blocks; ++b) {
      for (int i = 0; i < kB; ++i) { xl[i] = Noise(12000); xr[i] = Noise(12000); }
      run.Play(xl, xr);
    }
    const size_t stop = run.pos();
    const int sec = 44100;
    // the per-second level of the noise stretch's last 4 seconds: steady, not growing
    const double a = Rms(run.l, stop - 4 * sec, stop - 2 * sec), bb = Rms(run.l, stop - 2 * sec, stop);
    run.Silence(static_cast<int>(240.0 * 44100 / kB));
    std::vector<double> lev;
    size_t zero_at = 0;
    for (size_t p = stop; p + sec <= run.pos(); p += sec) lev.push_back(Rms(run.l, p, p + sec) + Rms(run.r, p, p + sec));
    for (size_t p = run.pos(); p > stop; --p) if (run.l[p - 1] || run.r[p - 1]) { zero_at = p; break; }
    int rises = 0;
    for (size_t i = 1; i < lev.size(); ++i) if (lev[i] > lev[i - 1] * 1.05 && lev[i] > 1.0) ++rises;
    // the decay a repeat, below the soft limit: from the first second under 1000 to 2 s later
    double per = 0;
    for (size_t i = 0; i + 2 < lev.size(); ++i)
      if (lev[i] < 1000 && lev[i + 2] > 0) { per = 20 * std::log10(lev[i + 2] / lev[i]) / 2; break; }
    const double rep_s = t ? 0 : Published(0, 0) * 256.0 / 22050;
    std::printf("    %s: noise in: rms %.0f then %.0f (last 4 s, 2 s each); tail %.2f dB/s; exact zeros from %.1f s after "
                "the input stopped; idle %s\n", t ? "random spread, 0.2 s" : "23 ms, shape 0", a, bb, per,
                (zero_at - stop) / 44100.0, (St(0).disp.flags & kDispIdle) ? "yes" : "no");
    if (!t) std::printf("      (%.4f s a repeat: %.3f dB a repeat; fb 0.95 x 32767 / 32768 = %.3f dB)\n", rep_s, per * rep_s,
                        20 * std::log10(FeedbackQ15(32767) / 32768.0));
    Check(bb < a * 1.1 && rises == 0, "95 % feedback: no growth under loud noise, the tail only falls");
    Check(zero_at && zero_at < run.pos() - 60 * static_cast<size_t>(sec) && (St(0).disp.flags & kDispIdle),
          "95 % feedback: the tail reaches exact zeros, then a minute of nothing, idle");
  }
  // freeze: noise with feedback 50 %, then frozen. Slot 0 keeps getting noise, slot 3 silence: their stores must stay
  // the same bytes (no input write), and slot 3's output (full wet, no dry) is exactly periodic.
  for (int t = 0; t < 2; ++t) {
    Set s;
    s.fb = 17246; s.mix = 32767; s.time = 21037; s.shape = t ? 30000 : 16384; s.pattern = 2;
    Run a, b;
    a.Start(0, s);
    b.Start(3, s);
    int16_t xl[kB], xr[kB], z[kB] = { 0 };
    for (int k = 0; k < static_cast<int>(3 * 44100 / kB); ++k) {
      for (int i = 0; i < kB; ++i) { xl[i] = Noise(10000); xr[i] = Noise(10000); }
      a.Play(xl, xr);
      b.Play(xl, xr);
    }
    s.freeze = 1;
    a.Params(s);
    b.Params(s);
    const size_t f0 = a.pos();
    for (int k = 0; k < static_cast<int>(60 * 44100 / kB); ++k) {
      for (int i = 0; i < kB; ++i) { xl[i] = Noise(10000); xr[i] = Noise(10000); }
      a.Play(xl, xr);
      b.Play(z, z);
    }
    const int sec = 44100;
    double lo = 1e9, hi = 0;
    for (size_t p = f0 + 5 * sec; p + sec <= a.pos(); p += sec) {
      const double v = Rms(a.l, p, p + sec) + Rms(a.r, p, p + sec);
      lo = std::fmin(lo, v); hi = std::fmax(hi, v);
    }
    const State &sa = St(0), &sb = St(3);
    long store = 0;
    for (int f = 0; f < kFrames; ++f)
      for (int bd = 0; bd < kBands; ++bd) {
        if (sa.clr.exps[f][bd] != sb.clr.exps[f][bd]) { ++store; continue; }
        if (sa.clr.exps[f][bd] == kZero) continue;
        for (int i = 2 * (kEdge[bd] - 1); i < 2 * (kEdge[bd + 1] - 1); ++i) if (sa.bins[f][i] != sb.bins[f][i]) ++store;
      }
    long diff = -1;
    if (!t) {                                      // one period: d hops, every band
      const size_t per = static_cast<size_t>(Published(3, 0)) * kHop44;
      diff = 0;
      for (size_t p = f0 + 5 * sec; p + per < b.pos(); ++p) if (b.l[p] != b.l[p + per] || b.r[p] != b.r[p + per]) ++diff;
    }
    std::printf("    freeze, %s: a minute frozen, noise still coming in: level per second %.1f .. %.1f (%.3f dB); the store "
                "against the one given silence: %ld bytes differ\n", t ? "zigzag spread" : "shape 0", lo, hi,
                20 * std::log10(hi / lo), store);
    if (diff >= 0) std::printf("      the silent one: samples that differ from one period (%d hops) later: %ld\n", Published(3, 0), diff);
    Check(20 * std::log10(hi / lo) < 0.5 && store == 0 && diff <= 0,
          t ? "freeze holds (spread times), the input not written" : "freeze holds, the input not written, the loop exactly periodic");
  }
}

void TestSilence() {
  std::printf("silence after a decay\n");
  Set s;
  s.fb = 20000; s.mix = 16384;
  Run run;
  run.Start(0, s);
  int16_t xl[kB], xr[kB];
  for (int b = 0; b < 300; ++b) {
    for (int i = 0; i < kB; ++i) { xl[i] = Noise(16000); xr[i] = Noise(16000); }
    run.Play(xl, xr);
  }
  const size_t stop = run.pos();
  run.Silence(static_cast<int>(90.0 * 44100 / kB));
  size_t last = 0;
  for (size_t p = run.pos(); p > stop; --p) if (run.l[p - 1] || run.r[p - 1]) { last = p; break; }
  const bool idle = (St(0).disp.flags & kDispIdle) != 0;
  std::printf("    feedback 58 %%, time 0.6: the last non-zero sample %.2f s after the input stopped; idle %s\n",
              (last - stop) / 44100.0, idle ? "yes" : "no");
  Check(last > 0 && last - stop < 30 * 44100u && idle, "exact zeros after the tail, the idle path engaged");
}

void TestSync() {
  std::printf("sync: the band times follow a tempo change\n");
  Set s;
  s.sync = 1; s.time = 14043; s.shape = 16384; s.fb = 0; s.mix = 32767;   // 1/8, no spread
  SetTempo(120);
  Run run;
  run.Start(0, s);
  run.Silence(kClear + 8);
  const int d120 = Published(0, 5);
  SetTempo(90);
  int hops = 0;
  while (Published(0, 5) == d120 && hops < 10) { run.Silence(8); ++hops; }
  const int d90 = Published(0, 5);
  std::printf("    1/8 at 120 BPM: %d hops (%.0f ms; 250 ms wanted); at 90: %d hops (%.0f ms; 333 wanted) after %d hop(s)\n",
              d120, d120 * 256000.0 / 22050, d90, d90 * 256000.0 / 22050, hops);
  Check(d120 == static_cast<int>(std::lround(0.25 / (256.0 / 22050))) && d90 == static_cast<int>(std::lround(1 / 3.0 / (256.0 / 22050))) && hops <= 1,
        "the division's time follows the tempo within a hop");
  // and the echo moves: an impulse after the change
  run.Silence(16);
  const long t0 = static_cast<long>(run.pos());
  run.Impulse(30000);
  run.Silence(static_cast<int>(0.6 * 44100 / kB));
  const std::vector<double> x = Side(run, 2);
  long at; double mag;
  PeakIn(x, 12, t0, t0 + static_cast<long>(0.55 * 44100), &at, &mag);
  std::printf("    the echo after the change: %.1f ms (%d hops = %.1f ms)\n", (at - t0) / 44.1, d90, d90 * 256000.0 / 22050);
  Check(std::labs((at - t0) - d90 * kHop44) <= kHop44, "the echo lands at the new time");
  // a tempo glide 120 -> 150 BPM over 3 s with a tone: the times move hop by hop (crossfaded), no glitch
  s.fb = 16000; s.mix = 16384; s.shape = 26000;
  SetTempo(120);
  run.Start(0, s);
  int changes = 0, last = Published(0, 20);
  int16_t x1[kB];
  double ph = 0;
  for (int b = 0; b < static_cast<int>(5 * 44100 / kB); ++b) {
    if (b > 1000 && b < 1000 + 2067) SetTempo(120 + 30.0 * (b - 1000) / 2067);
    for (int i = 0; i < kB; ++i) { x1[i] = static_cast<int16_t>(8000 * std::sin(ph)); ph += 2 * M_PI * 330 / 44100; }
    run.Play(x1, x1);
    if (Published(0, 20) != last) { ++changes; last = Published(0, 20); }
  }
  std::printf("    a 3 s glide 120 -> 150 BPM: band 20's time changed %d times (%d hops at the end)\n", changes, last);
  Check(changes >= 3, "sync follows a glide");
}

// A click measure: the largest second difference of the output, against the signal's own (a 330 Hz tone's second
// difference is 0.022 x its amplitude).
double Click(const std::vector<int16_t>& v, size_t a, size_t b) {
  double m = 0;
  for (size_t i = a + 2; i < b; ++i) m = std::fmax(m, std::fabs(static_cast<double>(v[i]) - 2.0 * v[i - 1] + v[i - 2]));
  return m;
}

void TestGlitch() {
  std::printf("time changes: crossfaded, no glitch (a 330 Hz tone, feedback 50 %%, full wet)\n");
  Set s;
  s.fb = 17246; s.mix = 32767; s.shape = 26000; s.time = 18000;
  Run run;
  run.Start(0, s);
  int16_t x[kB];
  double ph = 0;
  const int steady = static_cast<int>(3 * 44100 / kB);
  for (int b = 0; b < steady; ++b) {
    for (int i = 0; i < kB; ++i) { x[i] = static_cast<int16_t>(8000 * std::sin(ph)); ph += 2 * M_PI * 330 / 44100; }
    run.Play(x, x);
  }
  const double c0 = std::fmax(Click(run.l, 44100, run.pos()), Click(run.r, 44100, run.pos()));
  const double r0 = Rms(run.l, 44100, run.pos()) + Rms(run.r, 44100, run.pos());
  const size_t m0 = run.pos();
  int jumps = 0;
  for (int b = 0; b < static_cast<int>(6 * 44100 / kB); ++b) {
    if (b % 40 == 0) {                             // the time jumps between far values every 58 ms, and sweeps between
      s.time = (b / 40) % 3 == 0 ? 8000 : ((b / 40) % 3 == 1 ? 28000 : 18000 + (b % 7) * 300);
      s.shape = 6000 + (b * 37) % 26000;
      run.Params(s);
      ++jumps;
    }
    for (int i = 0; i < kB; ++i) { x[i] = static_cast<int16_t>(8000 * std::sin(ph)); ph += 2 * M_PI * 330 / 44100; }
    run.Play(x, x);
  }
  const double c1 = std::fmax(Click(run.l, m0, run.pos()), Click(run.r, m0, run.pos()));
  const double r1 = Rms(run.l, m0, run.pos()) + Rms(run.r, m0, run.pos());
  std::printf("    steady: largest second difference %.0f (level %.0f); %d jumps of time and shape: %.0f (level %.0f)\n",
              c0, r0, jumps, c1, r1);
  Check(c1 < 2.0 * c0 + 200, "no click when the times jump (second difference within 2x the steady signal's)");
}

void TestWords() {
  std::printf("control words round-trip (params -> the published display words)\n");
  int bad = 0;
  for (int i = 0; i < 4; ++i)
    for (int32_t w = kLo[i] - 200; w <= (kHi[i] + 200 > 32767 ? 32767 : kHi[i] + 200); w += 97) {
      Set s;
      Run run;
      run.Start(2, s);
      run.p[i] = static_cast<int16_t>(w);
      run.Silence(1);
      const Display& d = St(2).disp;
      const int32_t got = i == 0 ? d.time : i == 1 ? d.shape : i == 2 ? d.feedback : d.mix;
      const int32_t want = i == 2 ? FeedbackQ15(Decode(w, i)) : Decode(w, i);
      if (got != want) { ++bad; std::printf("    turn %d word %d: got %d want %d\n", i, w, got, want); }
    }
  const int16_t syncs[] = { -5, 0, 1, 2, 300 }, pats[] = { -1, 0, 1, 2, 3, 4, 99 }, damps[] = { -9, 0, 9830, 32767 };
  for (int16_t v : syncs) { Set s; Run run; run.Start(2, s); run.p[5] = v; run.Silence(1); if (St(2).disp.sync != (v > 0 ? 1 : 0)) ++bad; }
  for (int16_t v : pats) { Set s; Run run; run.Start(2, s); run.p[6] = v; run.Silence(1); if (St(2).disp.pattern != (v < 0 ? 0 : v > 3 ? 3 : v)) ++bad; }
  for (int16_t v : damps) { Set s; Run run; run.Start(2, s); run.p[7] = v; run.Silence(1); if (St(2).disp.damp != (v < 0 ? 0 : v)) ++bad; }
  for (int16_t v = 0; v < 4; ++v) {
    Set s; Run run; run.Start(2, s); run.p[COOP_FX_LATCH] = v; run.Silence(1);
    if (((St(2).disp.flags & kDispFreeze) != 0) != ((v & 1) != 0)) ++bad;
  }
  // the turns' ends: 0 and 32767 exactly
  Set s; s.time = 0; s.shape = 32767; s.fb = 32767; s.mix = 0;
  Run run; run.Start(2, s); run.Silence(1);
  const Display& d = St(2).disp;
  std::printf("    turns at the ends: time %d, shape %d, feedback %d (95 %% of 32767 = 31129), mix %d\n", d.time, d.shape, d.feedback, d.mix);
  if (d.time != 0 || d.shape != 32767 || d.feedback != FeedbackQ15(32767) || d.mix != 0) ++bad;
  std::printf("    %d mismatches\n", bad);
  Check(bad == 0, "every word decodes as declared and clamps");
}

// ---- the screen, against recording stand-ins for the core's screen calls (this test's, not ../screen_host.cc) ----

struct Drawn {
  int lines = 0, out_of_canvas = 0, by_colour[6] = { 0 };
  double max_r = 0, min_r = 1e9;
  int visible = 0;                                 // dots and the frozen dot shown at the last draw
  bool frz = false;
};
Drawn g_drawn;
char g_node[32];
bool g_vis[32];

int Colour(const uint8_t* c) {                     // blue, green, white, orange, pencil, body
  static const uint8_t k[6][3] = { { 0x69, 0x8E, 0xFF }, { 0x00, 0xED, 0x95 }, { 0xFF, 0xFF, 0xFF }, { 0xFF, 0x3A, 0x5D },
                                   { 0xDF, 0xD9, 0xFF }, { 0x45, 0x40, 0x4F } };
  for (int i = 0; i < 6; ++i) if (c[0] == k[i][0] && c[1] == k[i][1] && c[2] == k[i][2]) return i;
  return -1;
}

}  // namespace

extern "C" {
void* coop_scr_find(void*, const char* id) {
  if (id[0] == 'e') { const int i = std::atoi(id + 1); return (i >= 0 && i < 24) ? &g_node[i] : nullptr; }
  if (!std::strcmp(id, "frz")) return &g_node[24];
  return nullptr;
}
void coop_scr_transform(void*, const int32_t*) {}
void coop_scr_visible(void* n, int on) { g_vis[static_cast<char*>(n) - g_node] = on != 0; }
uint8_t* coop_scr_line_rgba(void*, const char*) { return nullptr; }
uint8_t* coop_scr_fill_rgba(void*, const char*) { return nullptr; }
void coop_scr_draw(void*, int) {
  g_drawn.visible = 0;
  for (int i = 0; i < 24; ++i) g_drawn.visible += g_vis[i];
  g_drawn.frz = g_vis[24];
}
void* coop_scr_raster(void) { return &g_node[31]; }
void coop_scr_line(void*, const int32_t* a, const int32_t* b, int32_t, const uint8_t* rgba) {
  ++g_drawn.lines;
  const int c = Colour(rgba);
  if (c >= 0) ++g_drawn.by_colour[c];
  for (const int32_t* p : { a, b }) {
    const double x = p[0] / 1024.0, y = p[1] / 1024.0;
    if (x < 0 || x > 320 || y < 0 || y > 160) ++g_drawn.out_of_canvas;
    const double r = std::hypot(x - 160, y - 88);
    g_drawn.max_r = std::fmax(g_drawn.max_r, r);
    g_drawn.min_r = std::fmin(g_drawn.min_r, r);
  }
}
void coop_scr_knobs(int16_t* o) { for (int i = 0; i < 4; ++i) o[i] = 0; }
void coop_scr_words(int16_t* o) { for (int i = 0; i < 8; ++i) o[i] = 0; }
int coop_scr_mods(void) { return 0; }
}

extern "C" const coop_fx_screen_t SCREEN_prism;

namespace {

void TestScreen() {
  std::printf("the screen (Sonar), drawn into recording stand-ins\n");
  char scr;
  SCREEN_prism.init(&scr);
  Set s;
  s.fb = 25000;
  Run run;
  run.Start(0, s);
  uint32_t bytes;
  coop_fx_view_t v;
  std::memset(&v, 0, sizeof(v));
  v.slot = 0;
  v.knobs[0] = static_cast<int16_t>(s.time); v.knobs[1] = static_cast<int16_t>(s.shape);
  v.knobs[2] = static_cast<int16_t>(s.fb); v.knobs[3] = static_cast<int16_t>(s.mix);
  v.words[2] = static_cast<int16_t>(s.damp);
  v.state = coop_fx_scratch(0, &bytes);
  v.state_bytes = bytes;
  // not live: the picture from the knobs
  g_drawn = Drawn();
  SCREEN_prism.update(&scr, 16, &v);
  const Drawn idle = g_drawn;
  std::printf("    not live: %d lines (blue %d, green %d, white %d, orange %d, pencil %d), radius %.1f .. %.1f, %d outside "
              "the canvas, %d dots\n", idle.lines, idle.by_colour[0], idle.by_colour[1], idle.by_colour[2], idle.by_colour[3],
              idle.by_colour[4], idle.min_r, idle.max_r, idle.out_of_canvas, idle.visible);
  Check(idle.lines > 0 && idle.out_of_canvas == 0 && idle.max_r <= 57 && idle.by_colour[1] == 24 && idle.by_colour[4] == 0 &&
        idle.visible == 0, "not live: the rings, the outline, the ticks from the knobs; no onset ring");
  // live: a hit, then frames of 16 ms; the onset ring and lit dots appear, and freeze shows the dot
  v.live = 1;
  run.Silence(20);
  SCREEN_prism.update(&scr, 16, &v);                // the onset count as found
  int16_t x[kB];
  for (int i = 0; i < kB; ++i) x[i] = static_cast<int16_t>(i < 8 ? 25000 : 0);
  run.Play(x, x);
  int pencil_frames = 0, dot_frames = 0, out = 0;
  double rmax = 0;
  for (int f = 0; f < 160; ++f) {                  // 2.56 s
    run.Silence(11);
    g_drawn = Drawn();
    SCREEN_prism.update(&scr, 16, &v);
    if (g_drawn.by_colour[4] > 0) ++pencil_frames;
    if (g_drawn.visible > 0) ++dot_frames;
    out += g_drawn.out_of_canvas;
    rmax = std::fmax(rmax, g_drawn.max_r);
  }
  std::printf("    live, after a hit: onsets %u; the onset ring in %d of 160 frames, lit dots in %d; %d points outside, "
              "radius up to %.1f\n", St(0).disp.onsets, pencil_frames, dot_frames, out, rmax);
  Check(St(0).disp.onsets >= 1 && pencil_frames > 50 && dot_frames > 5 && out == 0 && rmax <= 57,
        "live: the onset ring expands from the hit and lights the echoes it reaches");
  s.freeze = 1;
  run.Params(s);
  run.Silence(2);
  SCREEN_prism.update(&scr, 16, &v);
  Check(g_drawn.frz, "frozen: the orange dot");
}

void TestScratch() {
  std::printf("e8 scratch check\n");
  Set s;
  int16_t p[COOP_FX_PARAMS_MIN];
  Words(s, p);
  const long bad = coop_fx_scratch_check(&FX_prism, p, 600);
  Check(bad == 0, "two positions and a restart on dirty buffers give the same output");
}

void TestMono() {
  std::printf("mono positions: the mean of L and R against stereo (L = R noise in, full wet)\n");
  const int32_t shapes[3] = { 16384, 32767, 8000 };
  double worst = 0;
  for (int k = 0; k < 3; ++k) {
    Set s;
    s.mix = 32767; s.fb = 10000; s.shape = shapes[k]; s.pattern = k == 2 ? 3 : 0;
    Run run;
    run.Start(0, s);
    int16_t x[kB];
    for (int b = 0; b < static_cast<int>(6 * 44100 / kB); ++b) { for (int i = 0; i < kB; ++i) x[i] = Noise(12000); run.Play(x, x); }
    double pl = 0, pr = 0, pm = 0;
    for (size_t i = 2 * 44100; i < run.pos(); ++i) {
      const double a = run.l[i], b = run.r[i];
      pl += a * a; pr += b * b; pm += 0.25 * (a + b) * (a + b);
    }
    const double db = 10 * std::log10(pm / ((pl + pr) / 2));
    worst = std::fmin(worst, db);
    std::printf("    shape %.2f %s: L %.1f dB, R %.1f dB (stereo rms), mean %.2f dB against stereo\n", (shapes[k] * 2 - 32767) / 32767.0,
                k == 2 ? "random" : "ramp", 10 * std::log10(pl / ((pl + pr) / 2)), 10 * std::log10(pr / ((pl + pr) / 2)), db);
  }
  Check(worst > -3.3, "the mono mean loses about 3 dB at most");
}

void TestSlots() {
  std::printf("five slots independent\n");
  const int blocks = 900;
  std::vector<uint32_t> solo[COOP_FX_SLOTS];
  auto hash = [](const int16_t* a, const int16_t* b) { uint32_t h = 2166136261u; for (int i = 0; i < kB; ++i) { h = (h ^ static_cast<uint16_t>(a[i])) * 16777619u; h = (h ^ static_cast<uint16_t>(b[i])) * 16777619u; } return h; };
  auto input = [](int slot, int b, int16_t* l, int16_t* r) {
    uint32_t st = static_cast<uint32_t>(b) * 2654435761u + static_cast<uint32_t>(slot) * 977u + 1u;
    for (int i = 0; i < kB; ++i) {
      st = st * 1664525u + 1013904223u;
      const int burst = ((b / (20 + 7 * slot)) % 3) == 0;
      l[i] = static_cast<int16_t>(burst ? (static_cast<int32_t>(st >> 16) - 32768) / (2 + slot) : 0);
      r[i] = static_cast<int16_t>(burst ? (static_cast<int32_t>((st >> 8) & 0xffff) - 32768) / (2 + slot) : 0);
    }
  };
  auto params = [](int slot, int16_t* p) { Set s; s.time = 6000 + 5000 * slot; s.shape = 4000 + 6000 * slot; s.fb = 12000 + 4000 * slot; s.pattern = slot & 3; s.freeze = slot == 4; s.mix = 20000; Words(s, p); };
  for (int slot = 0; slot < COOP_FX_SLOTS; ++slot) {
    int16_t p[COOP_FX_PARAMS_MIN], il[kB], ir[kB], ol[kB], orr[kB];
    params(slot, p);
    coop_fx_scratch_dirty(slot);
    FX_prism.init(slot);
    for (int b = 0; b < blocks; ++b) { input(slot, b, il, ir); Block(slot, il, ir, ol, orr, p); solo[slot].push_back(hash(ol, orr)); }
  }
  for (int slot = 0; slot < COOP_FX_SLOTS; ++slot) { coop_fx_scratch_dirty(slot); FX_prism.init(slot); }
  int bad = 0;
  for (int b = 0; b < blocks; ++b)
    for (int k = 0; k < COOP_FX_SLOTS; ++k) {
      const int slot = (k * 3 + b) % COOP_FX_SLOTS;  // a different order every block
      int16_t p[COOP_FX_PARAMS_MIN], il[kB], ir[kB], ol[kB], orr[kB];
      params(slot, p);
      input(slot, b, il, ir);
      Block(slot, il, ir, ol, orr, p);
      if (hash(ol, orr) != solo[slot][static_cast<size_t>(b)]) ++bad;
    }
  std::printf("    %d blocks x 5 slots interleaved: %d blocks differ from each slot alone\n", blocks, bad);
  Check(bad == 0, "every slot's output is its own");
}

// ---- scenarios written to files (the Makefile compares them) ----

void Scenario(const char* path, bool idle_scenario, long blocks) {
  FILE* f = std::fopen(path, "wb");
  if (!f) { std::printf("cannot write %s\n", path); std::exit(1); }
  Set s;
  SetTempo(120);
  coop_fx_scratch_dirty(0);
  FX_prism.init(0);
  int16_t p[COOP_FX_PARAMS_MIN], il[kB], ir[kB], ol[kB], orr[kB];
  uint32_t rng = 0x1234567u;
  long idle_blocks = 0;
  for (long b = 0; b < blocks; ++b) {
    // the controls move in steps through the run (and while idle)
    const long seg = b / 700;
    s.time = static_cast<int32_t>((seg * 7919) % 32768);
    s.shape = static_cast<int32_t>((seg * 4271 + 9000) % 32768);
    s.fb = idle_scenario ? static_cast<int32_t>(8000 + (seg * 3001) % 16000) : static_cast<int32_t>((seg * 6007) % 32768);
    s.mix = static_cast<int32_t>(8000 + (seg * 5003) % 24000);
    s.pattern = static_cast<int32_t>(seg & 3);
    s.sync = (seg % 5) == 3;
    s.damp = static_cast<int32_t>((seg * 2111) % 32768);
    s.freeze = !idle_scenario && (seg % 7) == 5;
    if (b % 300 == 150) SetTempo(80 + (b / 300) % 9 * 15);
    Words(s, p);
    // the input: notes of noise and tones, with gaps; the idle scenario has long silences
    const long phase = idle_scenario ? b % 4000 : b % 900;
    const bool on = idle_scenario ? phase < 400 : phase < 500;
    for (int i = 0; i < kB; ++i) {
      rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
      const int32_t n = on ? (static_cast<int32_t>(rng >> 18) - 8192) : 0;
      const int32_t t = on ? ((static_cast<int32_t>((b * kB + i) * 911) & 0x7fff) - 16384) / 2 : 0;
      il[i] = static_cast<int16_t>(n + t);
      ir[i] = static_cast<int16_t>(n - t / 2);
    }
    Block(0, il, ir, ol, orr, p);
    if (St(0).disp.flags & kDispIdle) ++idle_blocks;
    for (int i = 0; i < kB; ++i) { int16_t w[2] = { ol[i], orr[i] }; std::fwrite(w, 2, 2, f); }
  }
  std::fclose(f);
  std::printf("%s: %ld blocks written, %ld idle\n", path, blocks, idle_blocks);
}

#if defined(__bfin__)
inline uint32_t Cycles() { uint32_t c; __asm__ __volatile__("%0 = CYCLES;" : "=d"(c)); return c; }
#if defined(PRISM_PROFILE)
extern "C" uint32_t prism_prof[16];
#endif

void Cost(const char* name, const Set& s0, int fill, int blocks, int what) {
  // what: 0 noise, 1 noise then freeze, 2 noise with the time and tempo moving every hop, 3 idle (silence from init),
  // 4 / 5 / 6 the transitions: silence (4: long enough to idle; 5: 40 blocks, not idle) or quiet noise (6: +-3 LSB)
  // for `fill` blocks, then noise, measured from its first block (the first echoes come back in the window)
  Set s = s0;
  SetTempo(120);
  coop_fx_scratch_dirty(0);
  FX_prism.init(0);
  int16_t p[COOP_FX_PARAMS_MIN], il[kB], ir[kB], ol[kB], orr[kB];
  Words(s, p);
  uint64_t sum = 0, by_blk[8] = { 0 };
  uint32_t mx = 0, mx_blk[8] = { 0 };
  int n = 0;
  for (int b = 0; b < fill + blocks; ++b) {
#if defined(PRISM_PROFILE)
    if (b == fill) for (int k = 0; k < 16; ++k) prism_prof[k] = 0;
#endif
    const int blk = St(0).blk;
    if (what == 1 && b == fill) { s.freeze = 1; Words(s, p); }
    if (what == 2 && (b % 8) == 0) { s.time = 8000 + (b * 997) % 20000; s.shape = (b * 1231) % 32768; Words(s, p); SetTempo(90 + (b % 64)); }
    const int amp = what == 3 || ((what == 4 || what == 5) && b < fill) ? 0 : (what == 6 && b < fill ? 3 : 12000);
    for (int i = 0; i < kB; ++i) { il[i] = amp ? Noise(amp) : 0; ir[i] = amp ? Noise(amp) : 0; }
    if (what >= 4 && b == fill - 1) std::printf("    (before the noise: %s)\n", (St(0).disp.flags & kDispIdle) ? "idle" : "not idle");
    int32_t l[kB], r[kB];
    for (int i = 0; i < kB; ++i) { l[i] = il[i] * 65536; r[i] = ir[i] * 65536; }
    const uint32_t c0 = Cycles();
    FX_prism.render(0, l, r, p, kB);
    const uint32_t c = Cycles() - c0;
    if (b >= fill) { sum += c; if (c > mx) mx = c; ++n; by_blk[blk] += c; if (c > mx_blk[blk]) mx_blk[blk] = c; }
    (void)ol; (void)orr;
  }
  std::printf("  %-52s mean %6u  max %6u  (%d blocks)%s\n", name, static_cast<unsigned>(sum / n), static_cast<unsigned>(mx), n,
              what == 3 ? ((St(0).disp.flags & kDispIdle) ? "  idle" : "  NOT idle") : "");
  std::printf("    by block of the hop, mean / max:");
  for (int k = 0; k < 8; ++k) std::printf(" %u/%u", static_cast<unsigned>(by_blk[k] * 8 / n), static_cast<unsigned>(mx_blk[k]));
  std::printf("\n");
#if defined(PRISM_PROFILE)
  static const char* const kPart[16] = { "fwd", "store", "sides", "out", "invL", "invR", "window", "ola", "hopctl", "in",
                                         "mix", "publish", "xload", "addterm", "peak", "quant" };
  std::printf("    a hop:");
  for (int k = 0; k < 16; ++k) std::printf(" %s %u", kPart[k], static_cast<unsigned>(prism_prof[k] * 8 / n));
  std::printf("\n");
#endif
}
#endif

}  // namespace

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "all";
  AnalysisInit();
  if (!std::strcmp(mode, "digest") && argc > 2) { Scenario(argv[2], false, argc > 3 ? std::atol(argv[3]) : 6000); return 0; }
  if (!std::strcmp(mode, "idle") && argc > 2) { Scenario(argv[2], true, argc > 3 ? std::atol(argv[3]) : 24000); return 0; }
#if defined(__bfin__)
  if (!std::strcmp(mode, "cycles")) {
    uint32_t sc;                                   // the simulator starts with the cycle counter off (SYSCFG CCEN)
    __asm__ __volatile__("%0 = SYSCFG;" : "=d"(sc));
    sc |= 2;
    __asm__ __volatile__("SYSCFG = %0; CSYNC;" : : "d"(sc));
    std::printf("prism: render cycles a block in bfin-elf-run (mean / max over the blocks after the fill)\n");
    Set d;
    Cost("defaults (time .6, shape .7, fb .55, mix .45, ramp)", d, 400, 512, 0);
    Set a = d; a.fb = 32767; a.shape = 32767; a.pattern = 3; a.damp = 0;
    Cost("feedback 95 %, shape +1, random", a, 1600, 512, 0);
    Set z = d; z.shape = 0; z.pattern = 1; z.time = 30000;
    Cost("time 1.6 s, shape -1, arch", z, 400, 512, 0);
    Cost("freeze (after 400 blocks of noise)", d, 400, 512, 1);
    Set y = d; y.sync = 1;
    Cost("sync, time / shape / tempo moving every hop", y, 400, 512, 2);
    Cost("idle (silence from init: the store empty)", d, 1700, 512, 3);
    Cost("idle, then noise", d, 1700, 512, 4);
    Cost("40 blocks of silence (not idle), then noise", d, 40, 512, 5);
    Cost("quiet noise (+-3 LSB), then noise", d, 400, 512, 6);
    Set f = d; f.fb = 32767; f.time = 30000;
    Cost("idle, then noise: feedback 95 %, time 1.6 s (3 s measured)", f, 1700, 2048, 4);
    return 0;
  }
#endif
  if (std::strcmp(mode, "all")) { std::printf("usage: prism_test [all | digest OUT | idle OUT | cycles]\n"); return 2; }
  std::printf("prism host test: State %u bytes (plugin.json scratch %u), Clr %u\n", static_cast<unsigned>(sizeof(State)),
              static_cast<unsigned>(COOP_FX_SCRATCH_BYTES), static_cast<unsigned>(sizeof(Clr)));
  TestWords();
  TestLaw();
  TestTimes();
  TestFeedback();
  TestStability();
  TestSilence();
  TestSync();
  TestGlitch();
  TestMono();
  TestSlots();
  TestScreen();
  TestScratch();
  std::printf(g_fail ? "prism: %d FAILED\n" : "prism: all passed\n", g_fail);
  return g_fail ? 1 : 0;
}
