#ifndef CONN_IO_H
#define CONN_IO_H
#include "common.h"
/* Send the rest of the request. Partial writes resume on the next call. Returns -1 or E_IO. */
int conn_send(conn_t *k, const config_t *cfg, stats_t *st);
/* Read the reply and check it for the current mode. Returns -1 (still waiting), OK, E_RESPONSE or E_IO. */
int conn_recv(conn_t *k, const config_t *cfg, stats_t *st);
#endif
