/* TCP/HTTP load tester: one thread, non-blocking sockets, poll(). Each request uses a new connection.
 * Output is key=value lines. This file holds the event loop; the other modules do the work:
 *   cli.c (options)  sched.c (when to start requests)  conn.c / conn_io.c (one connection)
 *   report.c (results)  stats.h (histogram, Welford) */
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "cli.h"
#include "conn.h"
#include "conn_io.h"
#include "report.h"
#include "sched.h"

volatile sig_atomic_t stop;
static void on_sig(int s) {
    (void)s;
    stop = 1;
}

/* Tell poll() what each slot waits for: connect/send -> writable, reply -> readable. */
static void build_pollfds(const conn_t *c, struct pollfd *pf, const config_t *cfg) {
    for (long i = 0; i < cfg->conc; i++) {
        pf[i].fd = c[i].fd; /* poll ignores fd = -1 */
        pf[i].events =
            (!c[i].connected || (cfg->mode != CONNECT && c[i].sent < (size_t)cfg->len)) ? POLLOUT : POLLIN;
        if (cfg->mode == ECHO && c[i].connected) pf[i].events |= POLLIN;
        pf[i].revents = 0;
    }
}

/* Advance one connection after poll(). Returns -1 while it is still running,
 * otherwise OK or the error type that ended it. */
static int step(conn_t *k, short ev, double now, const config_t *cfg, stats_t *st) {
    int result = -1;
    if (ev && !k->connected) result = conn_check_connect(k, now, cfg, st);
    if (result < 0 && (ev & POLLOUT) && k->sent < (size_t)cfg->len) result = conn_send(k, cfg, st);
    if (result < 0 && k->connected && (ev & (POLLIN | POLLHUP | POLLERR))) result = conn_recv(k, cfg, st);
    if (result < 0 && conn_timed_out(k, now, cfg)) result = E_TIMEOUT;
    return result;
}

int main(int argc, char **argv) {
    config_t cfg;
    parse_args(argc, argv, &cfg);
    struct addrinfo *ai;
    if (resolve_host(&cfg, &ai)) return 1;

    conn_t *c = calloc(cfg.conc, sizeof *c);
    struct pollfd *pf = calloc(cfg.conc, sizeof *pf);
    if (!c || !pf) {
        perror("calloc");
        return 1;
    }
    for (long i = 0; i < cfg.conc; i++)
        c[i].fd = -1;
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);

    stats_t st = {0};
    hist_init(&st.H[0]);
    hist_init(&st.H[1]);
    double t0 = now_ms(), last = t0;

    while (st.done < cfg.total && !stop) {
        fill_slots(c, ai, &cfg, &st, t0);
        build_pollfds(c, pf, &cfg);
        if (poll(pf, cfg.conc, poll_timeout(c, &cfg, &st, t0)) < 0 && errno != EINTR) {
            perror("poll");
            break;
        }
        double now = now_ms();
        for (long i = 0; i < cfg.conc; i++) {
            if (c[i].fd < 0) continue;
            int result = step(&c[i], pf[i].revents, now, &cfg, &st);
            if (result >= 0) conn_finish(&c[i], result, &st);
        }
        if (now - last >= 200) { /* progress line for the GUI */
            printf("progress=%ld/%ld\n", st.done, cfg.total);
            fflush(stdout);
            last = now;
        }
    }

    print_report(&cfg, &st, (now_ms() - t0) / 1e3);
    for (long i = 0; i < cfg.conc; i++)
        if (c[i].fd >= 0) close(c[i].fd);
    freeaddrinfo(ai);
    free(c);
    free(pf);
    return st.ok == cfg.total ? 0 : 1;
}
