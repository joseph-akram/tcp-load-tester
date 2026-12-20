/* Scheduling of new requests, including the open-loop mode (-r) used for coordinated omission. */
#include "conn.h"
#include "sched.h"

void fill_slots(conn_t *c, const struct addrinfo *ai, const config_t *cfg, stats_t *st, double t0) {
    for (long i = 0; i < cfg->conc; i++) {
        if (c[i].fd >= 0 || st->started >= cfg->total) continue;
        double due = cfg->rate ? t0 + st->started * 1e3 / cfg->rate : 0; /* intended start time */
        if (cfg->rate && now_ms() < due) continue;                       /* not due yet */
        st->started++;
        double t = now_ms();
        c[i] = (conn_t){.start = t, .sched = cfg->rate ? due : t};
        conn_open(&c[i], ai, st);
    }
}

/* How long poll() may sleep: until the next request is due, at most 10 ms. */
int poll_timeout(const conn_t *c, const config_t *cfg, const stats_t *st, double t0) {
    if (!cfg->rate || st->started >= cfg->total) return 10;
    int freeslot = 0;
    for (long i = 0; i < cfg->conc; i++)
        if (c[i].fd < 0) {
            freeslot = 1;
            break;
        }
    if (!freeslot) return 10;
    double w = t0 + st->started * 1e3 / cfg->rate - now_ms();
    return w <= 0 ? 0 : (w < 10 ? (int)w + 1 : 10);
}
