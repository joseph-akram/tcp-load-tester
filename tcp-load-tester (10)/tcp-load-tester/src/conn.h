#ifndef CONN_H
#define CONN_H
#include <netdb.h>
#include "common.h"
/* Start a non-blocking connection in slot k. Returns 1 if it is in progress, 0 if it failed at once. */
int conn_open(conn_t *k, const struct addrinfo *ai, stats_t *st);
/* Called when poll() reports the socket: did connect() succeed? Returns -1 (keep going), OK or E_CONNECT. */
int conn_check_connect(conn_t *k, double now, const config_t *cfg, stats_t *st);
/* True if the request has been running longer than the timeout. */
int conn_timed_out(const conn_t *k, double now, const config_t *cfg);
/* Record the outcome of a finished request and free its slot. */
void conn_finish(conn_t *k, int result, stats_t *st);
#endif
