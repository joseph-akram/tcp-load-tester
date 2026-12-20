# TCP Load Tester

A load-testing tool written in C. It sends many requests to a TCP or HTTP server and measures how
fast and how reliable the server is: throughput, latency (median, p95, p99), error rates and
connection behaviour. It comes with a command-line tool, a graphical control panel and a demo server.

*Systems Programming course project, idea 88.* Authors: Jana Aly Salah, Rawan Ahmed Shaher, Momen Alaa, Fraim Fady, Abdallah Mohamed, Andrea Tawfik, Ahmed Elsaaed, Mohamed Tarek, Joseph Akram

## Features
- Three test modes: `echo` (send text, expect it back), `http` (GET a page), `connect` (only connect).
- Concurrent connections with one thread (non-blocking sockets and `poll`), timeouts, clean Ctrl+C.
- Results: speed, bytes, connect time, latency min/avg/p50/p95/p99/max, standard deviation, error counts.
- Clear error messages: invalid input, unknown host, closed port, too many open files.
- GUI with progress bar, results table and a latency chart, plus a built-in demo server.
- **Bonus** (see `BONUS.md`): open-loop load with coordinated-omission correction, and fixed-memory
  statistics (log-linear histogram, Welford's algorithm).

## Requirements
Linux (Ubuntu, Kali, or Ubuntu under WSL), GCC, GNU Make, and GTK 3 for the GUI.

    sudo apt update
    sudo apt install -y build-essential pkg-config libgtk-3-dev

## Quick start
    make            # builds everything into build/
    make test       # 16 automated tests, ends with "SUMMARY: 16 passed, 0 failed"
    build/gui &     # opens the GUI

In the GUI: press **Start server** (demo target), then **Start test**, and read the results.

## Command line
    build/loadtest -p PORT [-h HOST] [-n REQUESTS] [-c CONCURRENCY] [-t TIMEOUT_MS]
                   [-m echo|http|connect] [-d PAYLOAD|PATH] [-r RATE]

| Option | Meaning | Default |
|---|---|---|
| `-p` | server port (required) | - |
| `-h` | server host | 127.0.0.1 |
| `-n` | number of requests (1 to 1,000,000) | 1000 |
| `-c` | requests in flight at once (1 to 1000) | 10 |
| `-t` | timeout per request in ms | 2000 |
| `-m` | mode: echo, http or connect | echo |
| `-d` | text to send (echo) or page path (http) | `ping` / `/` |
| `-r` | target rate in requests/s (open-loop, bonus) | off |

Examples:

    build/testserver 8080 echo &
    build/loadtest -p 8080 -n 5000 -c 100
    build/loadtest -h example.local -p 80 -m http -d /index.html
    build/loadtest -p 8080 -m connect -n 2000 -c 200

Output is one `key=value` per line (`success`, `requests_per_s`, `latency_p95_ms`, `err_*`, ...).
Exit code: 0 all requests succeeded, 1 some failed, 2 invalid usage.

## GUI
Left: settings and buttons. Right: latency chart and results table.
1. **Start server** runs the demo server on the chosen port (tick *1 s stall* to simulate a server pause).
2. **Start test** runs the load test. Every field is checked first; mistakes show in red.
3. **Target rate** is optional. With a rate, a *Corrected latency* section appears (see `BONUS.md`).
4. **Stop** interrupts a run and keeps the partial results.

Restart the demo server after changing the Mode.

## Demo server
`build/testserver PORT MODE` with MODE one of: `echo`, `http` (200 OK), `error` (500), `silent` (never
answers), `close` (closes at once), `stall` (echo, but pauses 1 s at the 20th connection).

## Tests
`make test` runs 16 automated cases: normal use, edge cases, error handling, invalid input, the
statistics unit test and the bonus checks. The GUI is tested manually (see the report).

## Project layout and modules
| File | Responsibility | Owner |
|---|---|---|
| `src/loadtest.c`, `src/common.h` | event loop (`main`, `step`, `build_pollfds`), shared types, Makefile, README | Jana Aly Salah |
| `src/conn.c` | connection lifecycle: open, connect check, timeout, finish | Rawan Ahmed Shaher |
| `src/conn_io.c` | sending the request, receiving and validating the reply | Momen Alaa |
| `src/cli.c` | command-line options, validation, request building, host lookup | Fraim Fady |
| `src/hist.h`, `tests/test_stats.c` | latency histogram (bonus) and its unit test | Abdallah Mohamed |
| `src/sched.c`, `BONUS.md` | request scheduling, open-loop rate, coordinated omission (bonus) | Andrea Tawfik |
| `src/report.c`, `src/welford.h` | results report, Welford statistics (bonus) | Ahmed Elsaaed |
| `src/gui.c` | graphical interface | Mohamed Tarek |
| `src/testserver.c`, `tests/test.sh` | demo server and the 16 automated tests, report assembly | Joseph Akram |

Generated binaries go to `build/` (removed by `make clean`).

## Known limitations
IPv4 only; HTTP success means status 2xx/3xx and the server closing the connection (body length is not
verified); no HTTPS; each request uses a new connection; DNS lookup happens before the test starts.
No unfinished features are known. Only test servers you own or have permission to test.

## Troubleshooting
- *Port already in use* when starting the demo server: run `pkill testserver`.
- *GUI does not open on WSL*: it needs WSLg (Windows 11 or recent Windows 10). The command-line tool works anyway.
- *Fewer than 16 tests shown*: run `bash tests/test.sh` and send the full output.
