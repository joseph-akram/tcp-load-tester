/* Types shared by all modules of the load tester. */
#ifndef COMMON_H
#define COMMON_H
#include <signal.h>
#include <stddef.h>
#include <time.h>
#include "stats.h"

#define MAX_CONC 1000
enum mode { ECHO, HTTP, CONNECT };
enum err { OK, E_CONNECT, E_TIMEOUT, E_IO, E_RESPONSE, E_COUNT };

typedef struct { /* one connection slot */
    int fd, connected;
    size_t sent, got;    /* bytes sent / received so far */
    double start, sched; /* real start / intended start (differ only with -r) */
    char head[16];       /* first bytes of an HTTP reply (status line) */
} conn_t;

typedef struct { /* settings from the command line */
    const char *host, *port, *data;
    long total, conc, timeout, rate;
    enum mode mode;
    char req[2048]; /* bytes sent on every connection */
    int len;
} config_t;

typedef struct { /* everything measured during the run */
    long started, done, ok, errs[E_COUNT], sockfail, conn_n;
    int sock_errno;
    unsigned long long tx, rx;
    double conn_sum;
    hist_t H[2]; /* H[0] measured latency, H[1] corrected for coordinated omission */
    welford_t W;
} stats_t;

extern volatile sig_atomic_t stop; /* set by SIGINT/SIGTERM */

static inline double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}
#endif
