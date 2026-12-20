/* Command line: option parsing, validation, request building, host lookup. */
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "cli.h"

static long parse_num(const char *s, long min, long max, const char *name) {
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || end == s || *end || v < min || v > max) {
        fprintf(stderr, "error: %s must be between %ld and %ld\n", name, min, max);
        exit(2);
    }
    return v;
}

static void usage(void) {
    fprintf(stderr, "usage: loadtest -p PORT [-h HOST] [-n REQUESTS] [-c CONCURRENCY]\n"
                    "       [-t TIMEOUT_MS] [-m echo|http|connect] [-d PAYLOAD|PATH] [-r RATE]\n");
    exit(2);
}

/* Read and validate the options, then build the request bytes. Exits with code 2 on bad input. */
void parse_args(int argc, char **argv, config_t *c) {
    *c = (config_t){.host = "127.0.0.1", .total = 1000, .conc = 10, .timeout = 2000, .mode = ECHO};
    int opt;
    while ((opt = getopt(argc, argv, "h:p:n:c:t:m:d:r:")) != -1) {
        switch (opt) {
        case 'h':
            c->host = optarg;
            break;
        case 'p':
            parse_num(optarg, 1, 65535, "port");
            c->port = optarg;
            break;
        case 'n':
            c->total = parse_num(optarg, 1, 1000000, "requests");
            break;
        case 'c':
            c->conc = parse_num(optarg, 1, MAX_CONC, "concurrency");
            break;
        case 't':
            c->timeout = parse_num(optarg, 1, 60000, "timeout");
            break;
        case 'm':
            if (!strcmp(optarg, "echo"))
                c->mode = ECHO;
            else if (!strcmp(optarg, "http"))
                c->mode = HTTP;
            else if (!strcmp(optarg, "connect"))
                c->mode = CONNECT;
            else
                usage();
            break;
        case 'd':
            c->data = optarg;
            break;
        case 'r':
            c->rate = parse_num(optarg, 1, 100000, "rate");
            break;
        default:
            usage();
        }
    }
    if (!c->port || optind != argc) usage();

    if (c->mode == HTTP) {
        const char *path = c->data && *c->data ? c->data : "/";
        if (*path != '/' || strpbrk(path, " \r\n")) {
            fprintf(stderr, "error: HTTP path must start with / and have no spaces\n");
            exit(2);
        }
        c->len = snprintf(c->req, sizeof c->req, "GET %s HTTP/1.1\r\nHost: %s\r\nConnection: close\r\n\r\n",
                          path, c->host);
    } else {
        c->len = snprintf(c->req, sizeof c->req, "%s", c->data && *c->data ? c->data : "ping\n");
    }
    if (c->len < 0 || c->len >= (int)sizeof c->req) {
        fprintf(stderr, "error: payload too long\n");
        exit(2);
    }
}

int resolve_host(const config_t *cfg, struct addrinfo **ai) {
    struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM};
    int rc = getaddrinfo(cfg->host, cfg->port, &hints, ai);
    if (rc) fprintf(stderr, "error: cannot resolve %s: %s\n", cfg->host, gai_strerror(rc));
    return rc;
}
