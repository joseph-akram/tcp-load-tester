/* Unit test: histogram percentiles vs exact sorted percentiles, Welford vs two-pass. */
#include <stdio.h>
#include <stdlib.h>
#include "stats.h"
static int cmp(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
int main(void) {
    enum { N = 100000 };
    static double v[N];
    static hist_t h;
    welford_t w = {0};
    int bad = 0;
    hist_init(&h);
    srand(42);
    for (int i = 0; i < N; i++) {
        v[i] = 0.1 + (rand() % 100000) / 100.0 * (rand() % 100 == 0 ? 5 : 1);
        hist_add(&h, v[i]);
        welford_add(&w, v[i]);
    }
    double mean = 0, ss = 0;
    for (int i = 0; i < N; i++)
        mean += v[i];
    mean /= N;
    for (int i = 0; i < N; i++)
        ss += (v[i] - mean) * (v[i] - mean);
    double sd = sqrt(ss / (N - 1));
    qsort(v, N, sizeof *v, cmp);
    int ps[] = {50, 95, 99};
    for (int k = 0; k < 3; k++) {
        double exact = v[(N * ps[k] + 99) / 100 - 1], got = hist_pct(&h, ps[k]);
        double rel = (got - exact) / exact;
        if (rel < -0.001 || rel > 1.0 / H_SUB + 0.001) {
            printf("p%d off: exact %.3f got %.3f\n", ps[k], exact, got);
            bad = 1;
        }
    }
    if (fabs(w.mean - mean) > 1e-9 * mean || fabs(welford_sd(&w) - sd) > 1e-9 * sd) {
        puts("welford mismatch");
        bad = 1;
    }
    for (uint64_t x = 0; x < 200000; x++)
        if (hist_upper(hist_index(x)) < x || hist_index(x) > hist_index(x + 1)) {
            printf("bucket bug at %llu\n", (unsigned long long)x);
            bad = 1;
            break;
        }
    return bad;
}
