/* Sending the request and validating the reply (echo, http, connect). */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "conn_io.h"

int conn_send(conn_t *k, const config_t *cfg, stats_t *st) {
    ssize_t n = send(k->fd, cfg->req + k->sent, cfg->len - k->sent, MSG_NOSIGNAL);
    if (n > 0) {
        k->sent += n;
        st->tx += n;
        return -1;
    }
    return (errno != EAGAIN && errno != EINTR) ? E_IO : -1;
}

int conn_recv(conn_t *k, const config_t *cfg, stats_t *st) {
    char buf[4096];
    ssize_t n = recv(k->fd, buf, sizeof buf, 0);
    int result = -1;
    if (n > 0) {
        st->rx += n;
        if (cfg->mode == ECHO) { /* reply must equal what we sent */
            if (k->got + n > (size_t)cfg->len || memcmp(buf, cfg->req + k->got, n))
                result = E_RESPONSE;
            else if (k->got + n == (size_t)cfg->len)
                result = OK;
        } else if (k->got < sizeof k->head - 1) { /* keep the start of the status line */
            size_t m = sizeof k->head - 1 - k->got;
            memcpy(k->head + k->got, buf, (size_t)n < m ? (size_t)n : m);
        }
        k->got += n;
        return result;
    }
    if (n == 0) { /* server closed: HTTP is OK if the status is 2xx/3xx */
        int status = 0;
        return cfg->mode == HTTP && sscanf(k->head, "HTTP/%*d.%*d %d", &status) == 1 && status >= 200 &&
                       status < 400
                   ? OK
                   : E_RESPONSE;
    }
    return (errno != EAGAIN && errno != EINTR) ? E_IO : -1;
}
