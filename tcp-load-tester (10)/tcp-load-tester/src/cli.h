#ifndef CLI_H
#define CLI_H
#include <netdb.h>
#include "common.h"
/* Read and validate the command line, build the request bytes. Exits with code 2 on bad input. */
void parse_args(int argc, char **argv, config_t *c);
/* Resolve the host name (IPv4). Prints an error and returns non-zero on failure. */
int resolve_host(const config_t *cfg, struct addrinfo **ai);
#endif
