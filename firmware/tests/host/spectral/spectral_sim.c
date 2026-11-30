/*
 * The shared spectral kernel in the Blackfin GNU simulator (bfin-elf-run): spectral_bfin.S against the C reference
 * (spectral.c built for the Blackfin with SPEC_C_REFERENCE, the job's SPEC_FLAG_C), bit for bit, for every N, both
 * directions, signals from silence to full-scale extremes and random spectra (every scale code of every pass kind is
 * hit and counted), the job split into slices on the asm path, and the cycles (the simulator's CYCLES: no cache or
 * SDRAM model, see README.md) of the one-shot calls and of each pass.
 *   wsl -e bash -lc 'cd /mnt/i/GitHub/coldsoldr/co-op/firmware && make -C tests/host/spectral sim'
 *
 * Copyright (C) 2026 coldsoldr. GPL-3.0-or-later with the OP-1 firmware permission.
 */
#include <stdio.h>
#include <string.h>

#include "spectral.h"

#define NMAX 4096

static uint32_t g_seed = 0x9e3779b9u;
static uint32_t rnd(void) { return spec_rand(&g_seed); }
static int g_fail = 0;
static int g_flags = 0;   /* 0 fused passes, or SPEC_FLAG_RADIX2 */

static inline uint32_t cycles(void) {
    uint32_t c;
    __asm__ __volatile__("%0 = CYCLES;" : "=d"(c));
    return c;
}

static int16_t g_in[NMAX] __attribute__((aligned(4)));
static int16_t g_c[NMAX] __attribute__((aligned(4)));
static int16_t g_a[NMAX] __attribute__((aligned(4)));

/* scale-code coverage through the job: [kind][scale + 2], kind 0 scan (unused), 1 fwd stage, 2 post, 3 pre, 4 inv stage */
static long g_cover[5][16];
static const char *const k_kind[5] = {"", "forward stage", "post-processing", "pre-processing", "inverse stage"};

/* A test input: kind 0 random at a random level, 1 full scale +-extremes, 2 constant, 3 silence or near, 4 sparse
 * impulses, 5 alternating extremes, 6 a slow ramp. */
static void make_input(int16_t *x, int n, int kind) {
    const int bits = 1 + (int)(rnd() % 16);
    for (int i = 0; i < n; ++i) {
        int32_t v;
        switch (kind) {
            case 1: v = (rnd() & 1) ? 32767 : -32768; break;
            case 2: v = (i == 0 || (rnd() & 0x3ff)) ? (int32_t)(rnd() >> 16) - 32768 : 0; v = (int16_t)(bits > 8 ? -32768 : 32767); break;
            case 3: v = (int32_t)(rnd() % 3) - 1; if (bits & 1) v = 0; break;
            case 4: v = (rnd() % 97 == 0) ? (int32_t)(rnd() >> 16) - 32768 : 0; break;
            case 5: v = (i & 1) ? -32768 : 32767; break;
            case 6: v = (int32_t)((i * 65535L) / n) - 32768; break;
            default: v = (int32_t)(rnd()) >> (16 + 16 - bits); break;
        }
        x[i] = (int16_t)v;
    }
}

/* Run a job pass by pass (records the scale codes) on the C or the asm path. */
static int32_t run_job(int16_t *d, int log2n, int inverse, int32_t e_in, int use_c, int cover) {
    SpecJob job;
    spec_job_start(&job, d, log2n, inverse, e_in);
    job.flags = (uint8_t)((use_c ? SPEC_FLAG_C : 0) | g_flags);
    while (!spec_job_done(&job)) {
        const int pass = job.pass;
        spec_job_run(&job, spec_job_pass_units(&job));
        if (cover && pass > 0) {
            int kind;
            const int last = job.left == 0;
            if (!inverse) kind = last ? 2 : 1;
            else kind = pass == 1 ? 3 : 4;
            ++g_cover[kind][job.scale + 2];
        }
    }
    return job.exponent;
}

static void compare(const char *what, int log2n, int kind, int32_t ec, int32_t ea) {
    const int n = 1 << log2n;
    if (memcmp(g_c, g_a, sizeof(int16_t) * n) != 0 || ec != ea) {
        if (++g_fail < 12) {
            int i = 0;
            while (i < n && g_c[i] == g_a[i]) ++i;
            printf("FAIL %s%s N %d kind %d: exp C %ld asm %ld, first difference at [%d] C %d asm %d\n", what,
                   g_flags ? " (radix-2)" : "", n, kind,
                   (long)ec, (long)ea, i, i < n ? g_c[i] : 0, i < n ? g_a[i] : 0);
            (void)0;
        }
    }
}

static void test_bits(void) {
    long jobs = 0;
    for (int log2n = SPEC_LOG2N_MIN; log2n <= SPEC_LOG2N_MAX; ++log2n) {
        const int n = 1 << log2n;
        const int rounds = log2n >= 12 ? 40 : 80;
        for (int r = 0; r < rounds; ++r) {
            const int kind = r % 7;
            make_input(g_in, n, kind);
            /* forward */
            memcpy(g_c, g_in, sizeof(int16_t) * n);
            memcpy(g_a, g_in, sizeof(int16_t) * n);
            const int32_t ec = run_job(g_c, log2n, 0, 0, 1, 0);
            const int32_t ea = run_job(g_a, log2n, 0, 0, 0, 1);
            compare("forward", log2n, kind, ec, ea);
            /* inverse of that spectrum, then of the raw input taken as a spectrum (any int16 is a valid one) */
            for (int which = 0; which < 2; ++which) {
                if (which) { memcpy(g_c, g_in, sizeof(int16_t) * n); memcpy(g_a, g_in, sizeof(int16_t) * n); }
                else memcpy(g_c, g_a, sizeof(int16_t) * n);
                const int32_t e_in = which ? (int32_t)(rnd() % 9) - 4 : ea;
                const int32_t ic = run_job(g_c, log2n, 1, e_in, 1, 0);
                const int32_t ia = run_job(g_a, log2n, 1, e_in, 0, 1);
                compare(which ? "inverse (raw spectrum)" : "inverse", log2n, kind, ic, ia);
            }
            jobs += 6;
        }
    }
    printf("bits, %s: %ld jobs, asm %s the C reference\n", g_flags ? "SPEC_FLAG_RADIX2" : "fused passes", jobs,
           g_fail ? "DIFFERS FROM" : "identical to");
    printf("scale codes hit (asm path, passes):\n");
    for (int k = 1; k < 5; ++k) {
        printf("  %-16s", k_kind[k]);
        for (int s = 0; s < 16; ++s) if (g_cover[k][s]) printf("  sc %+d: %ld", s - 2, g_cover[k][s]);
        printf("\n");
    }
}

/* Every kernel at every scale-code variant, called directly on random rectangles and pair runs (inputs with the
 * headroom the code assumes), C against asm. */
static void test_kernels(void) {
    static const int scs[] = {-2, -1, 0, 1, 2, 5, 13};
    long calls = 0;
    int bad = 0;
    for (int t = 0; t < 400; ++t) {
        const int sc = scs[t % 7], bits = sc >= 0 ? 14 - sc : (sc == -1 ? 15 : 16);
        const int log2n = 9, n = 512, m = n / 2;
        for (int i = 0; i < n; ++i) g_in[i] = (int16_t)((int32_t)rnd() >> (32 - bits));
        if (t & 8) for (int i = 0; i < n; ++i) if (rnd() & 1) g_in[i] = (int16_t)(g_in[i] < 0 ? -(1 << (bits - 1)) : (1 << (bits - 1)) - 1);
        for (int k = 0; k < 6; ++k) {
            SpecRect r;
            SpecPairs pr;
            int hc = 15, ha = 15;
            const int s = (int)(rnd() % 7), len = m >> (s + 1), G = 1 << s, fused = k == 2 || k == 3;
            const int by_group = (fused ? len / 2 : len) >= G;
            memcpy(g_c, g_in, sizeof(int16_t) * n);
            memcpy(g_a, g_in, sizeof(int16_t) * n);
            r.boff = fused ? 2 * len : 4 * len; r.base = g_c; r.bytes = 4 * m;
            if (by_group) { r.ai = 4; r.ti = 0; r.ao = 8 * len; r.to = 4; r.no = G; r.ni = fused ? len / 2 : len; }
            else { r.ai = 8 * len; r.ti = 4; r.ao = 4; r.to = 0; r.no = fused ? len / 2 : len; r.ni = G; }
            r.a = g_c; r.tw = spec_twiddle; r.tw2 = spec_twiddle;
            pr.n = 1 + (int32_t)(rnd() % 63); pr.pa = g_c + 2 * 64; pr.pb = g_c + 2 * 127; pr.tw = spec_twiddle + 2 * 64;
            if (pr.n > 32) pr.n = 32;
            switch (k) {
                case 0: hc = spec_k_fwd_c(&r, sc, 15); r.a = r.base = g_a; ha = spec_k_fwd_asm(&r, sc, 15); break;
                case 1: hc = spec_k_inv_c(&r, sc, 15); r.a = r.base = g_a; ha = spec_k_inv_asm(&r, sc, 15); break;
                case 2: if (fused && len < 2) continue;
                        hc = spec_k_fwd4_c(&r, sc, 15); r.a = r.base = g_a; ha = spec_k_fwd4_asm(&r, sc, 15); break;
                case 3: if (fused && len < 2) continue;
                        hc = spec_k_inv4_c(&r, sc, 15); r.a = r.base = g_a; ha = spec_k_inv4_asm(&r, sc, 15); break;
                case 4: spec_k_fpost_c(&pr, sc); pr.pa = g_a + 2 * 64; pr.pb = g_a + 2 * 127; spec_k_fpost_asm(&pr, sc); break;
                default: hc = spec_k_ipre_c(&pr, sc, 15); pr.pa = g_a + 2 * 64; pr.pb = g_a + 2 * 127;
                         ha = spec_k_ipre_asm(&pr, sc, 15); break;
            }
            ++calls;
            if (memcmp(g_c, g_a, sizeof(int16_t) * n) || hc != ha) {
                ++bad;
                if (++g_fail < 12) {
                    int i = 0;
                    while (i < n && g_c[i] == g_a[i]) ++i;
                    printf("FAIL kernel %d sc %d stage %d: h C %d asm %d, [%d] C %d asm %d\n", k, sc, s, hc, ha, i,
                           i < n ? g_c[i] : 0, i < n ? g_a[i] : 0);
                }
            }
        }
        (void)log2n;
    }
    printf("kernels: %ld direct calls (6 kernels x scale codes -2 .. +13, random shapes): %s\n", calls,
           bad ? "DIFFER" : "asm identical to C");
}

/* the asm job sliced (units per call) against the C one-shot */
static void test_slices(void) {
    static const uint32_t slices[] = {1, 2, 3, 5, 31, 64, 100, 255, 256, 257, 777};
    int bad = 0;
    long jobs = 0;
    for (int log2n = SPEC_LOG2N_MIN; log2n <= SPEC_LOG2N_MAX; ++log2n) {
        const int n = 1 << log2n;
        make_input(g_in, n, 0);
        memcpy(g_c, g_in, sizeof(int16_t) * n);
        const int32_t ec = run_job(g_c, log2n, 0, 0, 1, 0);
        for (unsigned s = 0; s < sizeof(slices) / sizeof(slices[0]); ++s) {
            for (int inverse = 0; inverse < 2; ++inverse) {
                SpecJob job;
                static int16_t want[NMAX] __attribute__((aligned(4)));
                memcpy(want, inverse ? g_c : g_in, sizeof(int16_t) * n);
                memcpy(g_a, want, sizeof(int16_t) * n);
                const int32_t we = run_job(want, log2n, inverse, ec, 1, 0);
                spec_job_start(&job, g_a, log2n, inverse, ec);
                job.flags = (uint8_t)g_flags;
                while (!spec_job_run(&job, slices[s])) {}
                if (memcmp(want, g_a, sizeof(int16_t) * n) || job.exponent != we) {
                    ++bad;
                    if (++g_fail < 12) printf("FAIL slices N %d %s slice %lu\n", n, inverse ? "inverse" : "forward", (unsigned long)slices[s]);
                }
                ++jobs;
            }
        }
    }
    printf("slices, %s: %ld asm jobs split into 1 .. 777 units a call: %s\n", g_flags ? "SPEC_FLAG_RADIX2" : "fused passes", jobs, bad ? "DIFFER" : "identical to the C one-shot");
}

static void test_cycles(void) {
    static const int sizes[] = {9, 11, 12};
    printf("\ncycles, %s (simulator CYCLES, full-scale noise, mean of 4 calls; no cache / SDRAM model):\n",
           g_flags ? "SPEC_FLAG_RADIX2" : "fused passes (default)");
    printf("| N | rfft C -O2 | rfft asm | irfft C -O2 | irfft asm |\n|---|---|---|---|---|\n");
    for (unsigned z = 0; z < sizeof(sizes) / sizeof(sizes[0]); ++z) {
        const int log2n = sizes[z], n = 1 << log2n;
        uint32_t t[4] = {0, 0, 0, 0};
        for (int rep = 0; rep < 4; ++rep) {
            make_input(g_in, n, 1);
            for (int i = 0; i < n; ++i) g_in[i] = (int16_t)((int32_t)rnd() >> 16);
            for (int use_c = 1; use_c >= 0; --use_c) {
                SpecJob job;
                int16_t *d = use_c ? g_c : g_a;
                memcpy(d, g_in, sizeof(int16_t) * n);
                uint32_t c0 = cycles();
                spec_job_start(&job, d, log2n, 0, 0);
                job.flags = (uint8_t)((use_c ? SPEC_FLAG_C : 0) | g_flags);
                spec_job_run(&job, job.left);
                t[use_c ? 0 : 1] += cycles() - c0;
                const int32_t e = job.exponent;
                c0 = cycles();
                spec_job_start(&job, d, log2n, 1, e);
                job.flags = (uint8_t)((use_c ? SPEC_FLAG_C : 0) | g_flags);
                spec_job_run(&job, job.left);
                t[use_c ? 2 : 3] += cycles() - c0;
            }
        }
        printf("| %d | %lu | %lu | %lu | %lu |\n", n, (unsigned long)(t[0] / 4), (unsigned long)(t[1] / 4),
               (unsigned long)(t[2] / 4), (unsigned long)(t[3] / 4));
    }

    /* per pass (asm), and a job spread over audio blocks: the peak and mean cycles a call */
    for (unsigned z = 0; z < sizeof(sizes) / sizeof(sizes[0]); ++z) {
        const int log2n = sizes[z], n = 1 << log2n;
        for (int inverse = 0; inverse < 2; ++inverse) {
            SpecJob job;
            for (int i = 0; i < n; ++i) g_in[i] = (int16_t)((int32_t)rnd() >> 16);
            memcpy(g_a, g_in, sizeof(int16_t) * n);
            if (inverse) { const int32_t e = spec_rfft(g_a, log2n, g_flags); spec_job_start(&job, g_a, log2n, 1, e); }
            else spec_job_start(&job, g_a, log2n, 0, 0);
            job.flags = (uint8_t)g_flags;
            printf("%s N %d, asm, cycles a pass:", inverse ? "irfft" : "rfft", n);
            while (!spec_job_done(&job)) {
                const uint32_t u = spec_job_pass_units(&job), c0 = cycles();
                spec_job_run(&job, u);
                const uint32_t dt = cycles() - c0;
                printf(" %lu (%lu.%lu)", (unsigned long)dt, (unsigned long)(dt / u), (unsigned long)(dt * 10 / u % 10));
            }
            printf("\n");
        }
    }
    {
        /* abyss-like: a 2048 forward + two inverses spread evenly over 8 blocks; a 4096 one over 16 */
        static const int cfg[][2] = {{11, 8}, {12, 16}, {9, 4}};
        for (unsigned z = 0; z < 3; ++z) {
            const int log2n = cfg[z][0], blocks = cfg[z][1], n = 1 << log2n;
            const uint32_t total = 3 * spec_job_units(log2n), slice = (total + blocks - 1) / blocks;
            SpecJob jobs[3];
            static int16_t b2[NMAX] __attribute__((aligned(4))), b3[NMAX] __attribute__((aligned(4)));
            for (int i = 0; i < n; ++i) g_in[i] = (int16_t)((int32_t)rnd() >> 16);
            memcpy(g_a, g_in, sizeof(int16_t) * n);
            spec_job_start(&jobs[0], g_a, log2n, 0, 0);
            jobs[0].flags = (uint8_t)g_flags;
            uint32_t peak = 0, sum = 0, lo = 0xffffffffu, used = 0;
            int cur = 0;
            for (int b = 0; b < blocks + 2 && cur < 3; ++b) {
                uint32_t left = slice, skip = 0;
                const uint32_t c0 = cycles();
                while (left && cur < 3) {
                    const uint32_t before = jobs[cur].left;
                    spec_job_run(&jobs[cur], left);
                    left -= before - jobs[cur].left;
                    if (spec_job_done(&jobs[cur])) {
                        if (cur == 0) {   /* the two inverses start from the spectrum (a plugin sets new phases here) */
                            const uint32_t m0 = cycles();   /* the test's copies are not FFT work: not counted */
                            memcpy(b2, g_a, sizeof(int16_t) * n);
                            memcpy(b3, g_a, sizeof(int16_t) * n);
                            skip = cycles() - m0;
                            spec_job_start(&jobs[1], b2, log2n, 1, jobs[0].exponent);
                            spec_job_start(&jobs[2], b3, log2n, 1, jobs[0].exponent);
                            jobs[1].flags = jobs[2].flags = (uint8_t)g_flags;
                        }
                        ++cur;
                    }
                }
                const uint32_t c = cycles() - c0 - skip;
                if (c > peak) peak = c;
                if (left == 0 && c < lo) lo = c;   /* full slices only */
                sum += c;
                ++used;
            }
            printf("rfft + 2 irfft N %d in %lu slices of %lu units: mean %lu, full slices %lu .. %lu cycles\n", n,
                   (unsigned long)used, (unsigned long)slice, (unsigned long)(sum / used), (unsigned long)lo,
                   (unsigned long)peak);
        }
    }
}

int main(void) {
    uint32_t sc;
    __asm__ __volatile__("%0 = SYSCFG;" : "=d"(sc));
    sc |= 2;   /* CCEN: CYCLES counts */
    __asm__ __volatile__("SYSCFG = %0; CSYNC;" : : "d"(sc));
    test_kernels();
    for (int m = 0; m < 2; ++m) {
        g_flags = m ? SPEC_FLAG_RADIX2 : 0;
        memset(g_cover, 0, sizeof(g_cover));
        test_bits();
        test_slices();
    }
    for (int m = 0; m < 2; ++m) {
        g_flags = m ? SPEC_FLAG_RADIX2 : 0;
        test_cycles();
    }
    printf("\nspectral sim: %s\n", g_fail ? "FAILED" : "all passed");
    return g_fail ? 1 : 0;
}
