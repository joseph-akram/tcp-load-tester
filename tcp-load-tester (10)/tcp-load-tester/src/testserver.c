/* Demo server: a target for the load tester and for the automated tests.
 *
 * Usage: testserver PORT MODE
 *   echo   - send back what was received
 *   http   - answer every request with "200 OK"
 *   error  - answer every request with "500 Error"
 *   silent - read the request but never answer (makes clients time out)
 *   close  - close every connection immediately
 *   stall  - like echo, but the server pauses 1 s when the 20th connection arrives
 *
 * One child process serves each connection: simple, and good enough for tests. */
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *const MODES[] = {"echo", "http", "error", "silent", "close", "stall"};

static int valid_mode(const char *m) {
    for (size_t i = 0; i < sizeof MODES / sizeof *MODES; i++)
        if (!strcmp(m, MODES[i])) return 1;
    return 0;
}

/* Serve one connection according to the mode, then return. */
static void serve(int c, const char *mode) {
    char buf[4096];
    if (!strcmp(mode, "close")) return;
    ssize_t n = read(c, buf, sizeof buf);
    if (n <= 0) return;
    if (!strcmp(mode, "silent")) {
        sleep(2);
    } else if (!strcmp(mode, "echo") || !strcmp(mode, "stall")) {
        if (write(c, buf, n) < 0) perror("write");
    } else {
        const char *reply = !strcmp(mode, "http") ? "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok"
                                                  : "HTTP/1.1 500 Error\r\nContent-Length: 0\r\n\r\n";
        if (write(c, reply, strlen(reply)) < 0) perror("write");
    }
}

int main(int argc, char **argv) {
    long port = argc == 3 ? strtol(argv[1], NULL, 10) : 0;
    if (port < 1 || port > 65535 || !valid_mode(argv[2])) {
        fprintf(stderr, "usage: testserver PORT echo|http|error|silent|close|stall\n");
        return 2;
    }
    const char *mode = argv[2];

    int s = socket(AF_INET, SOCK_STREAM, 0), one = 1;
    struct sockaddr_in addr = {.sin_family = AF_INET,
                               .sin_port = htons((unsigned short)port),
                               .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(s, (struct sockaddr *)&addr, sizeof addr) || listen(s, 1024)) {
        perror("listen");
        return 1;
    }
    signal(SIGCHLD, SIG_IGN); /* do not leave zombie children */
    signal(SIGPIPE, SIG_IGN);

    int connections = 0;
    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        if (!strcmp(mode, "stall") && ++connections == 20) sleep(1); /* simulate a server pause */
        if (fork() == 0) {
            close(s); /* the child must not keep the listening port busy */
            serve(c, mode);
            _exit(0);
        }
        close(c);
    }
}
