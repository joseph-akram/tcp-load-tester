/* Connection lifecycle: open, check connect result, timeout, finish. */
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>
#include "conn.h"

int conn_open(conn_t *k, const struct addrinfo *ai, stats_t *st) {
    k->fd = socket(ai->ai_family, ai->ai_socktype | SOCK_NONBLOCK, 0);
    if (k->fd < 0) {
        st->sockfail++;
        st->sock_errno = errno;
    }
    if (k->fd < 0 || (connect(k->fd, ai->ai_addr, ai->ai_addrlen) < 0 && errno != EINPROGRESS)) {
        if (k->fd >= 0) close(k->fd);
        k->fd = -1;
        st->errs[E_CONNECT]++;
        st->done++;
        return 0;
    }
    return 1;
}

int conn_check_connect(conn_t *k, double now, const config_t *cfg, stats_t *st) {
    int e = 0;
    socklen_t l = sizeof e;
    if (getsockopt(k->fd, SOL_SOCKET, SO_ERROR, &e, &l) < 0 || e) return E_CONNECT;
    k->connected = 1;
    st->conn_sum += now - k->start;
    st->conn_n++;
    return cfg->mode == CONNECT ? OK : -1;
}

int conn_timed_out(const conn_t *k, double now, const config_t *cfg) {
    return now - k->start >= cfg->timeout;
}

/* Record the outcome of a finished request and free its slot. */
void conn_finish(conn_t *k, int result, stats_t *st) {
    if (result == OK) {
        double t = now_ms();
        st->ok++;
        hist_add(&st->H[0], t - k->start); /* time since the request really started */
        hist_add(&st->H[1], t - k->sched); /* time since it SHOULD have started */
        welford_add(&st->W, t - k->start);
    } else {
        st->errs[result]++;
    }
    st->done++;
    close(k->fd);
    k->fd = -1;
}
