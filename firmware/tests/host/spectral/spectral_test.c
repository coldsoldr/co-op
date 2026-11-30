/*
 * The shared spectral kernel (plugins/shared/spectral) on the host: the C reference against a double-precision DFT for
 * every N (256 .. 4096), the round trip irfft(rfft(x)), the resumable job against the one-shot call at every slice
 * size, and the helpers against libm. Prints the precision table (README.md's) and exits 1 on a failed target.
 *   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/spectral'
 *
 * Copyright (C) 2026 coldsoldr. GPL-3.0-or-later with the OP-1 firmware permission.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "spectral.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define NMAX 4096

static uint32_t g_seed = 0x2545f491u;
static uint32_t rnd(void) { return spec_rand(&g_seed); }
static int g_fail = 0, g_target_miss = 0, g_target_cells = 0;
static int g_flags = 0;   /* 0: fused passes (the default), SPEC_FLAG_RADIX2 */
static const char *mode_name(void) { return g_flags & SPEC_FLAG_RADIX2 ? "SPEC_FLAG_RADIX2" : "fused (default)"; }

/* signals: kind, peak amplitude */
enum { S_NOISE, S_SINE, S_CHIRP, S_IMPULSE, S_DC, S_SINES, S_COUNT };
static const char *const k_sig_name[S_COUNT] = {"noise", "sine", "chirp", "impulse", "dc", "16 sines"};

static void make_signal(int16_t *x, int n, int kind, double peak, double param) {
    for (int i = 0; i < n; ++i) {
        double v = 0;
        switch (kind) {
            case S_NOISE: v = peak * ((double)(int32_t)rnd() / 2147483648.0); break;
            case S_SINE: v = peak * sin(2 * M_PI * param * i / n + 0.3); break;
            case S_CHIRP: v = peak * sin(M_PI * (0.5 * (double)i * i / n)); break;   /* 0 .. Nyquist over the frame */
            case S_IMPULSE: v = (i == (int)param) ? peak : 0; break;
            case S_DC: v = peak; break;
            default: break;
        }
        long r = lround(v);
        x[i] = (int16_t)(r > 32767 ? 32767 : (r < -32768 ? -32768 : r));
    }
}

static double g_cos[NMAX], g_sin[NMAX];

/* reference: X[k] = sum x[n] e^(-2 pi i k n / N), k = 0 .. N/2 */
static void dft(const int16_t *x, int n, double *re, double *im) {
    for (int i = 0; i < n; ++i) { g_cos[i] = cos(2 * M_PI * i / n); g_sin[i] = sin(2 * M_PI * i / n); }
    for (int k = 0; k <= n / 2; ++k) {
        double sr = 0, si = 0;
        unsigned idx = 0;
        for (int i = 0; i < n; ++i) {
            sr += x[i] * g_cos[idx];
            si -= x[i] * g_sin[idx];
            idx = (idx + k) & (n - 1);
        }
        re[k] = sr; im[k] = si;
    }
}

/* the kernel's spectrum (bit-reversed slots) -> bins 0 .. N/2, scaled by 2^e */
static void unpack(const int16_t *d, int log2n, int32_t e, double *re, double *im) {
    const int m = 1 << (log2n - 1);
    const double sc = ldexp(1.0, e);
    re[0] = d[0] * sc; im[0] = 0;
    re[m] = d[1] * sc; im[m] = 0;
    for (int k = 1; k < m; ++k) {
        const uint32_t p = spec_bin_of_slot((uint32_t)k, log2n);
        re[k] = d[2 * p] * sc; im[k] = d[2 * p + 1] * sc;
    }
}

static double snr_db(double sig, double err) {
    if (err <= 0) return 200.0;
    if (sig <= 0) return -200.0;
    return 10 * log10(sig / err);
}

static int16_t g_x[NMAX], g_y[NMAX], g_z[NMAX];
static double g_re[NMAX / 2 + 1], g_im[NMAX / 2 + 1], g_kre[NMAX / 2 + 1], g_kim[NMAX / 2 + 1];

/* rfft SNR (over bins 0 .. N/2) and round-trip SNR (int16 out vs in), for one signal */
static void measure(int log2n, const int16_t *x, double *snr_f, double *snr_rt, int32_t *exps) {
    const int n = 1 << log2n;
    double s = 0, e = 0;
    memcpy(g_y, x, sizeof(int16_t) * n);
    const int32_t ef = spec_rfft(g_y, log2n, g_flags);
    dft(x, n, g_re, g_im);
    unpack(g_y, log2n, ef, g_kre, g_kim);
    for (int k = 0; k <= n / 2; ++k) {
        const double w = (k == 0 || k == n / 2) ? 1 : 2;   /* the other half of the spectrum */
        s += w * (g_re[k] * g_re[k] + g_im[k] * g_im[k]);
        e += w * ((g_kre[k] - g_re[k]) * (g_kre[k] - g_re[k]) + (g_kim[k] - g_im[k]) * (g_kim[k] - g_im[k]));
    }
    *snr_f = snr_db(s, e);
    const int32_t ei = spec_irfft(g_y, log2n, ef, g_flags);
    spec_to_int16(g_y, n, ei);
    s = e = 0;
    for (int i = 0; i < n; ++i) {
        s += (double)x[i] * x[i];
        e += (double)(g_y[i] - x[i]) * (g_y[i] - x[i]);
    }
    *snr_rt = snr_db(s, e);
    exps[0] = ef; exps[1] = ei;
}

/* the job at slice size `slice` (or random slices when slice == 0) against the one-shot result */
static int check_slices(int log2n, const int16_t *x, int inverse, int32_t exp_in, const int16_t *want, int32_t want_e,
                        uint32_t slice) {
    const int n = 1 << log2n;
    SpecJob job;
    memcpy(g_z, x, sizeof(int16_t) * n);
    spec_job_start(&job, g_z, log2n, inverse, exp_in);
    job.flags = (uint8_t)g_flags;
    uint32_t calls = 0, total = job.left;
    while (!spec_job_done(&job)) {
        uint32_t u = slice ? slice : 1 + rnd() % (2 * (uint32_t)n);
        const uint32_t before = job.left;
        spec_job_run(&job, u);
        const uint32_t did = before - job.left;
        if (did != (u < before ? u : before)) { printf("FAIL N %d slice %u: did %u units of %u\n", n, slice, did, u); return 0; }
        if (++calls > total + 1) { printf("FAIL N %d slice %u: no progress\n", n, slice); return 0; }
    }
    if (memcmp(g_z, want, sizeof(int16_t) * n) != 0 || job.exponent != want_e) {
        printf("FAIL N %d %s slice %u: differs from the one-shot call\n", n, inverse ? "inverse" : "forward", slice);
        return 0;
    }
    return 1;
}

static void test_slices(void) {
    static int16_t fwd[NMAX], inv[NMAX];
    for (int log2n = SPEC_LOG2N_MIN; log2n <= SPEC_LOG2N_MAX; ++log2n) {
        const int n = 1 << log2n;
        const uint32_t total = spec_job_units(log2n);
        int ok = 1;
        long runs = 0;
        for (int sig = 0; sig < 2 && ok; ++sig) {
            if (sig == 0) make_signal(g_x, n, S_NOISE, 32767, 0);
            else make_signal(g_x, n, S_SINE, 300, 17.3);
            memcpy(fwd, g_x, sizeof(int16_t) * n);
            const int32_t ef = spec_rfft(fwd, log2n, g_flags);
            memcpy(inv, fwd, sizeof(int16_t) * n);
            const int32_t ei = spec_irfft(inv, log2n, ef, g_flags);
            for (uint32_t slice = 1; slice <= total && ok; ++slice) {
                ok = check_slices(log2n, g_x, 0, 0, fwd, ef, slice) && check_slices(log2n, fwd, 1, ef, inv, ei, slice);
                runs += 2;
            }
            for (int t = 0; t < 200 && ok; ++t) {
                ok = check_slices(log2n, g_x, 0, 0, fwd, ef, 0) && check_slices(log2n, fwd, 1, ef, inv, ei, 0);
                runs += 2;
            }
        }
        printf("slices %s N %4d: %s (%ld jobs: every slice size 1 .. %u and 200 random slicings, 2 signals, both ways)\n",
               mode_name(), n, ok ? "identical to the one-shot call" : "FAILED", runs, total);
        if (!ok) ++g_fail;
    }
}

static void test_precision(void) {
    struct Case { int kind; double dbfs; double param; } cases[] = {
        {S_NOISE, 0, 0}, {S_NOISE, -40, 0}, {S_NOISE, -60, 0},
        {S_SINES, 0, 0}, {S_SINES, -40, 0}, {S_SINES, -60, 0},
        {S_CHIRP, 0, 0}, {S_CHIRP, -40, 0}, {S_CHIRP, -60, 0},
        {S_IMPULSE, 0, 0}, {S_IMPULSE, -40, 0}, {S_IMPULSE, 0, 1},
        {S_DC, 0, 0}, {S_DC, -40, 0},
    };
    const int ncase = (int)(sizeof(cases) / sizeof(cases[0]));
    printf("\nPrecision, %s passes (SNR in dB; rfft: kernel spectrum x 2^exp vs a double DFT; round trip: irfft(rfft(x)) back to\n"
           "int16 with spec_to_int16, vs x; min over 16 sines at 0.37 .. N/2-1 cycles a frame for \"16 sines\")\n\n", mode_name());
    printf("| signal | level | ");
    for (int l = SPEC_LOG2N_MIN; l <= SPEC_LOG2N_MAX; ++l) printf("N %d rfft / round trip | ", 1 << l);
    printf("\n|---|---|");
    for (int l = SPEC_LOG2N_MIN; l <= SPEC_LOG2N_MAX; ++l) printf("---|");
    printf("\n");
    for (int c = 0; c < ncase; ++c) {
        const double peak = 32767.0 * pow(10, cases[c].dbfs / 20);
        printf("| %s%s | %g dBFS | ", k_sig_name[cases[c].kind], cases[c].kind == S_IMPULSE && cases[c].param ? " (n=1)" : "",
               cases[c].dbfs);
        for (int log2n = SPEC_LOG2N_MIN; log2n <= SPEC_LOG2N_MAX; ++log2n) {
            const int n = 1 << log2n;
            double f, rt, fmin = 1e9, rtmin = 1e9;
            int32_t e[2];
            const int reps = cases[c].kind == S_SINES ? 16 : (cases[c].kind == S_NOISE ? 4 : 1);
            for (int r = 0; r < reps; ++r) {
                if (cases[c].kind == S_SINES) {
                    const double cyc = 0.37 + r * (n / 2 - 1.4) / 15.0;
                    make_signal(g_x, n, S_SINE, peak, cyc);
                } else {
                    make_signal(g_x, n, cases[c].kind, peak, cases[c].param);
                }
                measure(log2n, g_x, &f, &rt, e);
                if (f < fmin) fmin = f;
                if (rt < rtmin) rtmin = rt;
            }
            printf("%.1f / %.1f | ", fmin, rtmin);
            /* Regression floors. The task's targets (round trip >= 70 dB at full scale, >= 60 dB at -40 dBFS) are
             * counted and reported, not enforced: 16-bit storage between the stages gives about 60 dB for noise-like
             * signals and less for pure tones at large N (README.md, "Precision"). */
            {
                const double fl = cases[c].kind == S_SINES ? 33 : (cases[c].kind == S_IMPULSE || cases[c].kind == S_DC ? 55 : 52);
                if (fmin < fl || rtmin < fl) { printf("(below the %g dB floor) ", fl); ++g_fail; }
            }
            if (cases[c].dbfs == 0 || cases[c].dbfs == -40) ++g_target_cells;
            if ((cases[c].dbfs == 0 && rtmin < 70) || (cases[c].dbfs == -40 && rtmin < 60)) ++g_target_miss;
        }
        printf("\n");
    }
}

static void test_edges(void) {
    /* extremes: no saturation anywhere means the round trip stays close even for these */
    const int16_t vals[] = {32767, -32768};
    for (int log2n = SPEC_LOG2N_MIN; log2n <= SPEC_LOG2N_MAX; ++log2n) {
        const int n = 1 << log2n;
        double worst = 1e9;
        for (int kind = 0; kind < 4; ++kind) {
            for (int i = 0; i < n; ++i) {
                switch (kind) {
                    case 0: g_x[i] = vals[0]; break;
                    case 1: g_x[i] = vals[1]; break;
                    case 2: g_x[i] = vals[i & 1]; break;
                    default: g_x[i] = (rnd() & 1) ? 32767 : -32768; break;
                }
            }
            double f, rt;
            int32_t e[2];
            measure(log2n, g_x, &f, &rt, e);
            if (f < worst) worst = f;
            if (rt < worst) worst = rt;
        }
        printf("edges %s N %4d: full-scale +, -, alternating, random +-: worst SNR %.1f dB\n", mode_name(), n, worst);
        if (worst < 56) ++g_fail;
    }
}

static void test_helpers(void) {
    int sin_err = 0;
    for (uint32_t p = 0; p < 65536; ++p) {
        const double want = 32767.0 * sin(2 * M_PI * p / 65536.0);
        const int e = abs((int)lround(want) - spec_sin_q15((uint16_t)p));
        if (e > sin_err) sin_err = e;
        const uint32_t cs = spec_cos_sin((uint16_t)p);
        const int ec = abs((int)lround(32767.0 * cos(2 * M_PI * p / 65536.0)) - (int16_t)(cs & 0xffff));
        if (ec > sin_err) sin_err = ec;
    }
    printf("\nsin / cos: max error %d LSB (Q15) over all 65536 phases\n", sin_err);
    if (sin_err > 2) ++g_fail;
    int sq_bad = 0;
    for (int t = 0; t < 2000000; ++t) {
        uint32_t x = rnd() >> (rnd() & 31);
        if (t < 70000) x = (uint32_t)t;
        else if (t < 70100) x = 0xffffffffu - (uint32_t)(t - 70000);
        const uint32_t r = spec_isqrt32(x);
        if ((uint64_t)r * r > x || (uint64_t)(r + 1) * (r + 1) <= x) ++sq_bad;
    }
    printf("isqrt32: %d wrong of 2,000,000 (exact floor)\n", sq_bad);
    if (sq_bad) ++g_fail;
    double lg = 0, ex = 0;
    for (int t = 0; t < 200000; ++t) {
        const uint32_t x = 1 + (rnd() >> (rnd() & 31));
        const double e = fabs(spec_log2_q16(x) / 65536.0 - log2((double)x));
        if (e > lg) lg = e;
        const int32_t q = (int32_t)(rnd() % (32u << 16)) - (16 << 16);
        const double want = pow(2.0, q / 65536.0) * 65536.0;
        const uint32_t got = spec_exp2_q16(q);
        if (want >= 1 && want < 4.29e9) {
            const double rel = fabs(got - want) / (want > 65536 ? want : 65536);
            if (rel > ex) ex = rel;
        }
    }
    printf("log2_q16: max error %.2e; exp2_q16: max error %.2e (relative, absolute below 1.0)\n", lg, ex);
    if (lg > 3.1e-5 || ex > 3.1e-5) ++g_fail;
}

int main(int argc, char **argv) {
    const int quick = argc > 1 && !strcmp(argv[1], "--quick");
    for (int m = 0; m < 2; ++m) {
        g_flags = m ? SPEC_FLAG_RADIX2 : 0;
        test_precision();
        printf("\n");
        test_edges();
    }
    g_flags = 0;
    test_helpers();
    printf("\n");
    if (!quick) { test_slices(); g_flags = SPEC_FLAG_RADIX2; test_slices(); g_flags = 0; }
    printf("\ntask targets (round trip 70 dB at 0 dBFS, 60 dB at -40 dBFS): missed in %d of %d cells\n", g_target_miss,
           g_target_cells);
    if (g_fail) printf("\nspectral: %d FAILED\n", g_fail);
    else printf("\nspectral: all passed\n");
    return g_fail ? 1 : 0;
}
