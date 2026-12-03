/*
 * main.c  -  Dot product kernel: C version vs. x86-64 assembly version
 *
 * sdot = sum_{i=0}^{n-1} A[i] * B[i]       (double precision)
 *
 * Build as x64 (Debug and Release). Requires dotprod.asm (MASM).
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <windows.h>

#define RUNS 20

#ifdef _DEBUG
#define MODE_NAME "Debug"
#else
#define MODE_NAME "Release"
#endif

extern void dot_asm(long long n, const double *A, const double *B, double *sdot);

static void dot_c(long long n, const double *A, const double *B, double *sdot)
{
    double sum = 0.0;
    for (long long i = 0; i < n; i++)
        sum += A[i] * B[i];
    *sdot = sum;
}

typedef void (*kernel_fn)(long long, const double *, const double *, double *);

static uint64_t rng_state = 88172645463325252ULL;
static double rnd01(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (double)(rng_state >> 11) * (1.0 / 9007199254740992.0); /* 2^-53 */
}

static double time_kernel(kernel_fn k, long long n, const double *A,
                          const double *B, double *result)
{
    LARGE_INTEGER freq, t0, t1;
    double total_ms = 0.0;
    QueryPerformanceFrequency(&freq);

    for (int r = 0; r < RUNS; r++) {
        QueryPerformanceCounter(&t0);
        k(n, A, B, result);
        QueryPerformanceCounter(&t1);
        total_ms += (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart;
    }
    return total_ms / RUNS;
}

static void small_test(void)
{
    double A[8], B[8], sdot_c = 0.0, sdot_asm = 0.0;
    for (int i = 0; i < 8; i++) { A[i] = i + 1; B[i] = 8 - i; }

    dot_c(8, A, B, &sdot_c);
    dot_asm(8, A, B, &sdot_asm);

    printf("Small test (n=8, expected 120.0)\n");
    printf("  C   : %.1f\n", sdot_c);
    printf("  x64 : %.1f   -> %s\n\n", sdot_asm,
           (sdot_c == 120.0 && sdot_asm == 120.0) ? "PASS" : "FAIL");
}

int main(void)
{
    const int exps[3] = { 20, 24, 30 };      /* n = 2^20, 2^24, 2^30 */
    double avg_c[3] = { 0 }, avg_asm[3] = { 0 };
    long long used_n[3] = { 0 };
    int ok[3] = { 0 };

    printf("=== Dot Product Kernel: C vs x86-64 (%s mode, %d runs each) ===\n\n",
           MODE_NAME, RUNS);

    small_test();

    for (int k = 0; k < 3; k++) {
        int e = exps[k];
        long long n = 0;
        double *A = NULL, *B = NULL;

        for (; e >= 20; e--) {
            n = 1LL << e;
            A = (double *)malloc((size_t)n * sizeof(double));
            B = (double *)malloc((size_t)n * sizeof(double));
            if (A && B) break;
            free(A); free(B); A = B = NULL;
        }
        if (!A || !B) { printf("Allocation failed for 2^%d, skipping.\n", exps[k]); continue; }
        if (e != exps[k])
            printf("[note] 2^%d too large for this machine; using 2^%d instead.\n", exps[k], e);

        printf("n = 2^%d = %lld  (%.2f GiB per vector)\n", e, n,
               (double)n * sizeof(double) / (1024.0 * 1024.0 * 1024.0));

        for (long long i = 0; i < n; i++) { A[i] = rnd01(); B[i] = rnd01(); }

        double sdot_c = 0.0, sdot_asm = 0.0;

        avg_c[k]   = time_kernel(dot_c,   n, A, B, &sdot_c);
        avg_asm[k] = time_kernel(dot_asm, n, A, B, &sdot_asm);
        used_n[k]  = n;

        double rel = fabs(sdot_c - sdot_asm) / (fabs(sdot_c) > 0 ? fabs(sdot_c) : 1.0);
        int identical = (memcmp(&sdot_c, &sdot_asm, sizeof(double)) == 0);
        ok[k] = (rel <= 1e-9);

        printf("  sdot (C)   = %.6f\n", sdot_c);
        printf("  sdot (x64) = %.6f\n", sdot_asm);
        printf("  correctness check: %s (rel. error = %.3e, bit-identical = %s)\n",
               ok[k] ? "PASS" : "FAIL", rel, identical ? "yes" : "no");
        printf("  avg time (C)   = %.3f ms\n", avg_c[k]);
        printf("  avg time (x64) = %.3f ms\n\n", avg_asm[k]);

        free(A);
        free(B);
    }

    printf("=== Summary (%s mode, average of %d runs) ===\n", MODE_NAME, RUNS);
    printf("%-14s %-14s %-14s %-10s %s\n", "n", "C (ms)", "x64 (ms)", "C/x64", "check");
    for (int k = 0; k < 3; k++) {
        if (!used_n[k]) continue;
        printf("%-14lld %-14.3f %-14.3f %-10.3f %s\n", used_n[k], avg_c[k], avg_asm[k],
               avg_c[k] / avg_asm[k], ok[k] ? "PASS" : "FAIL");
    }

    printf("\nPress Enter to exit...");
    getchar();
    return 0;
}
