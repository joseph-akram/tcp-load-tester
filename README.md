<div align="center">

# ⚡ TCP Load Tester — Project 88

**A Configurable, Event-Driven TCP & HTTP Load Testing System Built in C**

[![Language](https://img.shields.io/badge/Language-C-00599C?style=for-the-badge&logo=c&logoColor=white)](https://en.wikipedia.org/wiki/C_(programming_language))
[![Networking](https://img.shields.io/badge/Networking-Non--Blocking_Sockets-4B0082?style=for-the-badge&logo=linux&logoColor=white)](https://man7.org/linux/man-pages/man2/poll.2.html)
[![GUI](https://img.shields.io/badge/GUI-GTK-4A86CF?style=for-the-badge&logo=gtk&logoColor=white)](https://www.gtk.org/)
[![Tests](https://img.shields.io/badge/Tests-16%2F16_Passed-2EA44F?style=for-the-badge&logo=gnu-bash&logoColor=white)](#automated-testing)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](#license)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Joseph_Akram-0A66C2?style=for-the-badge&logo=linkedin&logoColor=white)](https://www.linkedin.com/in/josephakram/)

*A repeatable systems programming tool featuring a single-threaded `poll()` event loop, bounded-memory latency statistics, open-loop coordinated-omission correction, a GTK control panel, a local demo server, and an automated regression suite.*

[Overview](#overview) · [Architecture](#system-architecture) · [Operating Modes](#operating-modes) · [Functional Requirements](#functional-requirements-fr1--fr12) · [Execution Model](#execution-model) · [Advanced Measurements](#advanced-measurements) · [GUI Preview](#graphical-user-interface) · [Output Format](#output-format) · [Automated Testing](#automated-testing) · [How to Run](#how-to-run) · [Team](#team-contributions) · [Limitations](#limitations--future-work) · [License](#license)

</div>

---

## Overview

**TCP Load Tester (Project 88)** is a configurable TCP and HTTP performance testing tool built in **C** for **Systems Programming**. Manual checks are difficult to repeat and fail to reveal how a service behaves under sustained or concurrent load. This project provides a unified, repeatable way to understand server performance before deployment by sending a configurable number of requests over TCP or HTTP while controlling concurrency and measuring throughput, latency distributions, error rates, and connection behavior through both a **CLI** and a **GTK GUI**.

### Problem, Solution & Outcome

| Stage | Description |
| :--- | :--- |
| **The Challenge** | Manual checks are difficult to repeat and do not reveal how a service behaves under sustained or concurrent load. |
| **The Solution** | Send a configurable number of requests over TCP or HTTP while controlling concurrency and measuring performance. |
| **The Outcome** | A unified tool that reports throughput, latency, error rates, and connection behavior through CLI and GUI. |

### Core Deliverables

| Deliverable | Binary / Script | Description |
| :--- | :--- | :--- |
| **Load Generator** | `loadtest` | Single-threaded, event-driven C CLI engine with non-blocking sockets |
| **Graphical Panel** | `gui` | GTK control panel that launches the same load generator and parses results |
| **Demo Target** | `testserver` | Local TCP/HTTP target server for demonstrations and stall simulation |
| **Test Suite** | `tests/test.sh` | Automated Bash regression suite (16 repeatable test cases) |

---

## System Architecture

The system is structured around three primary runtime components supported by automated tests and bounded-memory statistics modules:

- **User Interface (`src/gui.c`):** Collects settings, validates input, launches the tester, and presents live progress, summary tables, and a latency chart.
- **Core Engine (`src/loadtest.c`):** Single-threaded, event-driven C engine with non-blocking TCP sockets.
- **Test Target (`src/testserver.c`):** Demo server or any permitted TCP / HTTP endpoint.
- **Verification (`tests/test.sh`):** 16 repeatable automated test cases covering normal behavior, edge cases, errors, validation, and advanced measurement algorithms.
- **Measurement (`src/hist.h`, `src/welford.h`):** Fixed-memory histogram and Welford statistics modules.
- **Integration (`Makefile`, `README.md`, `BONUS.md`):** Build automation with `-Wall -Wextra` and full technical documentation.

### Data Flow

```text
settings + arguments  ──►  loadtest (C engine)  ──►  TCP / HTTP requests  ──►  target server
                                  │
                                  ▼
             stdout key=value output  ──►  GUI parser  ──►  progress, table & latency chart
```

### Repository Structure

```text
tcp-load-tester/
├── .clang-format
├── .gitignore
├── BONUS.md                  # Documentation for open-loop scheduling & stats
├── Makefile                  # Build automation (-Wall -Wextra)
├── README.md                 # Project documentation
├── src/
│   ├── cli.c / cli.h         # CLI argument parsing, validation, host lookup
│   ├── common.h              # Shared definitions and structures
│   ├── conn.c / conn.h       # Connection lifecycle (open, check, timeout, close)
│   ├── conn_io.c / conn_io.h # Non-blocking send/recv and reply validation
│   ├── gui.c                 # GTK graphical control panel & result parser
│   ├── hist.h                # Fixed-memory log-linear latency histogram (512 counters)
│   ├── loadtest.c            # Main single-threaded poll() event loop & integration
│   ├── report.c / report.h   # Metrics reporting (key=value format)
│   ├── sched.c / sched.h     # Open-loop scheduling & coordinated-omission correction
│   ├── stats.h               # Statistics interface
│   ├── testserver.c          # Local demo server (with optional 1 s stall mode)
│   └── welford.h             # Welford's one-pass mean & variance algorithm
└── tests/
    ├── test.sh               # Automated Bash regression suite (16 test cases)
    └── test_stats.c          # Unit tests for histogram & Welford statistics
```

---

## Operating Modes

The tester supports three configurable operating modes via CLI or GUI:

| Mode | Purpose | Behavior | Success Criterion |
| :--- | :--- | :--- | :--- |
| **`echo`** | Request & Verify | Sends a configurable text payload over TCP | Received reply equals the sent payload byte for byte and is complete |
| **`http`** | Web Check | Sends an `HTTP/1.1 GET` request to a specified path | Status line indicates `HTTP 2xx` or `3xx`; connection then closes |
| **`connect`** | Connectivity Check | Opens a TCP connection without an application payload | Succeeds as soon as the TCP connection is established |

### Configurable Inputs

| Parameter | Range / Options | Description |
| :--- | :--- | :--- |
| **Host + Port** | Target endpoint | IPv4 host or hostname and port number |
| **Requests** | `1` to `1,000,000` | Total number of requests to execute |
| **Concurrency** | `1` to `1,000` | Maximum in-flight non-blocking connections |
| **Timeout** | `1` to `60,000 ms` | Per-request timeout threshold |
| **Payload / Path** | String | Echo text payload or HTTP request path |
| **Target Rate** | Optional (`req/s`) | Enables open-loop scheduling and coordinated-omission correction |

---

## Functional Requirements (FR1 – FR12)

The project report marks **FR1 through FR12** as implemented:

| Area | Implemented Behavior |
| :--- | :--- |
| **Load Control** | `N` requests, `C` in-flight connections, and three operating modes (`echo`, `http`, `connect`). |
| **Timeout & Stop** | Per-request timeout, clean `Ctrl+C` / Stop handling, and preserved partial results. |
| **Performance Metrics** | Throughput, bytes transferred, latency distribution, and connect time. |
| **Error Visibility** | Classified failures and overall error rate. |
| **Input Validation** | Clear messages for invalid values, paths, hosts, and ports. |
| **GUI Control** | Configure, validate, start, stop, inspect results, and view latency chart. |
| **Advanced Measurement** | Open-loop scheduling and coordinated-omission corrected latency reporting. |
| **Fixed-Memory Stats** | Histogram percentiles, standard deviation, and 95% confidence interval. |

### Quality Targets
- Correct handling of partial reads and writes across event-loop iterations
- Avoid blocking on slow servers
- Clean, bounded memory behavior
- Reproducible automated tests
- Clean compilation with `-Wall -Wextra`

---

## Execution Model

Rather than spawning one thread per connection (which introduces lock coordination and thread overhead), a **single thread** coordinates up to **1,000 concurrent sockets** using a `poll()` event loop with a **10 ms tick**:

1. **Fill Free Slots:** Create non-blocking sockets and call `connect()`.
2. **Build Poll Set:** Track the readiness events required by every active slot.
3. **Wait with `poll()`:** Use a `10 ms` event-loop tick to check socket readiness.
4. **Process Readiness:** Check `SO_ERROR`, continue partial sends, and receive/validate replies.
5. **Finish & Reuse:** Record the outcome, close the socket, and reuse the slot.

### Why This Design?
- No per-connection threads or lock coordination
- Partial reads and writes are handled seamlessly across loop iterations
- A slot is immediately reused after each request completes
- Scales up to `1,000` concurrent connections
- A stop signal (`Ctrl+C` / Stop) preserves partial results

### Connection Lifecycle & Core OS Calls
The measured request latency covers the full cycle:
`RESOLVE (getaddrinfo)` → `CONNECT (socket + connect)` → `TRANSFER (send / recv)` → `VALIDATE (mode rules)` → `CLOSE (close + record)`

**Core System Calls Used:**
`socket` · `connect` · `poll` · `getsockopt(SO_ERROR)` · `send(MSG_NOSIGNAL)` · `recv` · `close` · `clock_gettime`

---

## Advanced Measurements

### 1. Open-Loop Scheduling & Coordinated Omission Correction (`sched.c`)
A closed-loop load generator waits for responses before sending the next request, which can hide the time requests spent waiting behind a slow server. In open-loop mode, requests are scheduled at fixed intervals ($t_0 + i / \text{RATE}$) even when the server pauses.

* **Documented Stall Demo:** `200 req @ 200/s` with a `1 s` server stall:
  * **Measured p99:** `0.3 ms`
  * **Corrected p99:** `1,001 ms` *(includes the time requests waited behind the stall)*

### 2. Bounded-Memory Statistics (`hist.h` & `welford.h`)
The tester avoids storing and sorting every individual latency sample:
* **Log-Linear Histogram (`hist.h`):** Maps each latency into a bucket using the power of two and four additional bits. Uses **512 fixed counters** regardless of request count, with a maximum relative bucket error of **6.25%**.
* **Welford's Algorithm (`welford.h`):** Numerically stable one-pass update that calculates the running mean and variance without retaining all observations.
* **95% Confidence Interval:** Calculated as:
  $$\text{95\% CI of the mean latency} = 1.96 \times \frac{\sigma}{\sqrt{n}}$$

---

## Graphical User Interface

The GTK GUI (`src/gui.c`) launches the exact same `loadtest` binary—it does not replace the systems code. It collects and validates settings, spawns the tester, parses `stdout` `key=value` and `progress=done/total` output, and renders a live progress bar, latency overview chart, summary table, and error breakdown.

### Documented GUI Runs

| Metric | Report Run | Latest Screenshot Run |
| :--- | ---: | ---: |
| **Mode / Target** | `echo` (`127.0.0.1:8080`) | `echo` (`127.0.0.1:8080`) |
| **Requests Succeeded** | `1,000 / 1,000` | `1,000 / 1,000` |
| **Error Rate** | `0.00%` | `0.00%` |
| **Test Duration** | `0.157 s` | `0.270 s` |
| **Observed Speed** | `6,385.8 req/s` | `3,708.3 req/s` |
| **Average Connect Time** | `0.034 ms` | `0.065 ms` |
| **Bytes Sent / Received** | `5,000` / `5,000` | `5,000` / `5,000` |
| **Fastest / Average / Slowest** | `0.643 ms` / `1.541 ms` / `3.455 ms` | `1.324 ms` / `2.649 ms` / `4.553 ms` |
| **Median (p50) / p95 / p99** | `1.535 ms` / `2.175 ms` / `3.199 ms` | `2.687 ms` / `3.711 ms` / `4.351 ms` |

---

## Output Format

The output is designed to be readable by humans and straightforward for the GUI to parse—one `key=value` item per line:

```text
progress=done/total
success=1000
requests_per_s=9171.5
latency_p95_ms=2.124
```

### Measured Categories
* **Throughput:** Requests per second (`req/s`)
* **Traffic:** Bytes sent and received
* **Latency:** `min`, `average`, `p50`, `p95`, `p99`, `max`
* **Variability:** Standard deviation + 95% confidence interval
* **Errors:** Connect failures, timeouts, network I/O errors, bad responses + error rate
* **Connections:** Opened connections + average connect time

---

## Automated Testing

The Bash test suite (`tests/test.sh`) exercises normal behavior, edge cases, input validation, error handling, and advanced algorithms:

```text
SUMMARY: 16 passed, 0 failed
```

| Category | Coverage Highlights |
| :--- | :--- |
| **Normal + Edge** | Echo, HTTP, connect-only, concurrency boundaries, open-loop rate |
| **Error Handling** | HTTP 500, timeout, early close, unavailable port, file descriptor exhaustion |
| **Input Validation** | Invalid concurrency, non-numeric requests, malformed HTTP path |
| **Statistics** | Histogram and Welford unit test (`test_stats.c`); coordinated-omission correction test |

---

## How to Run

### 1. Clone the Repository

```bash
git clone [https://github.com/joseph-akram/TCP-load-tester-10.git](https://github.com/joseph-akram/TCP-load-tester-10.git)
cd TCP-load-tester-10
```

### 2. Build the Project

```bash
make
```

### 3. Run the Automated Test Suite

```bash
make test
```

### 4. Launch the Demo Server & Run a CLI Test

In terminal 1:
```bash
./testserver
```

In terminal 2:
```bash
./loadtest --host 127.0.0.1 --port 8080 --requests 1000 --concurrency 10 --mode echo
```

### 5. Launch the GTK GUI

```bash
./gui
```

---

## Limitations & Future Work

### Current Boundaries (Known Limitations)
* IPv4 only; the first resolved address is used
* DNS resolution is blocking before the test starts
* HTTP body length is not verified
* Latency includes event-loop overhead from the `poll()` tick
* GUI was tested manually; automated tests run on loopback

### Potential Extensions (Future Work)
* IPv6 support
* HTTPS / TLS support
* HTTP keep-alive
* Ramp-up load profiles
* CSV export
* Latency histogram inside the GUI
* Automated GUI tests

> **Usage Notice:** The tester should only be used against servers you own or are authorized to test.

---

## Team Contributions

Nine members · One integrated system · Clearly separated responsibilities.

| # | Name | Student ID | Responsibility | Key Files |
| :--- | :--- | :--- | :--- | :--- |
| 01 | **Joseph Akram Youssef** | `692400259` | Demo server, automated tests & report assembly | `testserver.c`, `tests/test.sh` |
| 02 | **Jana Aly Salah** | `692400351` | Event loop and integration | `loadtest.c`, `common.h`, `Makefile`, `README` |
| 03 | **Rawan Ahmed Shaher** | `692400317` | Connection lifecycle: open, connect check, timeout, finish | `conn.c` |
| 04 | **Momen Alaa** | `692400033` | Sending, receiving, and reply validation | `conn_io.c` |
| 05 | **Fraim Fady** | `692400086` | Command line, validation, request building, host lookup | `cli.c` |
| 06 | **Abdallah Mohamed** | `692400545` | Latency histogram and its unit test | `hist.h` |
| 07 | **Andrea Tawfik** | `692400221` | Open-loop scheduling and coordinated-omission correction | `sched.c`, `BONUS.md` |
| 08 | **Ahmed Elsaaed** | `692300051` | Results report and Welford statistics | `report.c`, `welford.h` |
| 09 | **Mohamed Tarek** | `692400233` | Graphical interface | `gui.c` |

---

## License

This project is licensed under the **MIT License**.

Copyright (c) 2026 Joseph Akram & Project 88 Team

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
