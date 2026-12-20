/* Welford's one-pass mean and variance (numerically stable). */
#ifndef WELFORD_H
#define WELFORD_H
#include <math.h>
#include <stdint.h>

typedef struct {
    uint64_t n;
    double mean, m2;
} welford_t;
static inline void welford_add(welford_t *w, double x) {
    w->n++;
    double d = x - w->mean;
    w->mean += d / w->n;
    w->m2 += d * (x - w->mean); /* uses the updated mean: numerically stable */
}
static inline double welford_sd(const welford_t *w) { return w->n > 1 ? sqrt(w->m2 / (w->n - 1)) : 0; }
static inline double welford_ci95(const welford_t *w) {
    return w->n > 1 ? 1.96 * welford_sd(w) / sqrt((double)w->n) : 0;
}
#endif
