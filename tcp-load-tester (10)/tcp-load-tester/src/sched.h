#ifndef SCHED_H
#define SCHED_H
#include <netdb.h>
#include "common.h"
/* Open new connections in free slots. With a rate (-r), request i is due at t0 + i / rate. */
void fill_slots(conn_t *c, const struct addrinfo *ai, const config_t *cfg, stats_t *st, double t0);
/* How long poll() may sleep: until the next request is due, at most 10 ms. */
int poll_timeout(const conn_t *c, const config_t *cfg, const stats_t *st, double t0);
#endif
