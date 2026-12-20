/* Latency histogram: log-linear buckets (HDR-histogram idea), fixed memory. */
#ifndef HIST_H
#define HIST_H
#include <stdint.h>
#include <string.h>

#define H_SUB 16      /* 16 sub-buckets per power of two => relative error <= 1/16 */
#define H_BUCKETS 512 /* values up to about 2^35 microseconds */
typedef struct {
    uint64_t n, count[H_BUCKETS], min_us, max_us;
} hist_t;

/* Bucket of a value in microseconds. Below 16 each value has its own bucket;
 * above, e = floor(log2 v) picks the power of two and the next 4 bits pick the sub-bucket. */
static inline int hist_index(uint64_t v) {
    if (v < H_SUB) return (int)v;
    int e = 63 - __builtin_clzll(v);
    int idx = (e - 3) * H_SUB + (int)((v >> (e - 4)) & (H_SUB - 1));
    return idx < H_BUCKETS ? idx : H_BUCKETS - 1;
}
/* Largest value that falls in bucket idx (an upper bound, so percentiles are conservative). */
static inline uint64_t hist_upper(int idx) {
    if (idx < H_SUB) return (uint64_t)idx;
    int e = idx / H_SUB + 3, s = idx % H_SUB;
    return (((uint64_t)(H_SUB + s + 1)) << (e - 4)) - 1;
}
static inline void hist_init(hist_t *h) {
    memset(h, 0, sizeof *h);
    h->min_us = UINT64_MAX;
}
static inline void hist_add(hist_t *h, double ms) {
    uint64_t v = ms <= 0 ? 0 : (uint64_t)(ms * 1000.0);
    h->count[hist_index(v)]++;
    h->n++;
    if (v < h->min_us) h->min_us = v;
    if (v > h->max_us) h->max_us = v;
}
/* Nearest-rank percentile (p in 1..100) in ms: walk buckets until the rank is reached. */
static inline double hist_pct(const hist_t *h, int p) {
    if (!h->n) return 0;
    uint64_t rank = (h->n * p + 99) / 100, seen = 0;
    for (int i = 0; i < H_BUCKETS; i++) {
        seen += h->count[i];
        if (seen >= rank) {
            uint64_t u = hist_upper(i);
            return (u > h->max_us ? h->max_us : u) / 1000.0;
        }
    }
    return h->max_us / 1000.0;
}
#endif
