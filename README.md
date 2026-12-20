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

[Overview](#overview) · [Architecture](#system-architecture) · [Operating Modes](#operating-modes) · [Execution Model](#execution-model) · [Advanced Measurement](#advanced-measurement-bonus-algorithms) · [GUI Preview](#graphical-user-interface) · [Testing](#automated-testing) · [How to Run](#how-to-run) · [Team](#team-contributions) · [License](#license)

</div>

---

## Overview

**TCP Load Tester (Project 88)** is a configurable TCP and HTTP performance testing tool built in **C** for **Systems Programming**. Manual checks are difficult to repeat and fail to reveal how a service behaves under sustained or concurrent load. This project solves that by generating a configurable number of requests over TCP or HTTP while controlling concurrency and reporting throughput, latency distributions, error rates, and connection behavior through both a **CLI** and a **GTK GUI**.

### Core Deliverables

| Deliverable | Binary / Script | Description |
| :--- | :--- | :--- |
| **Load Generator** | `loadtest` | Single-threaded, event-driven C CLI engine with non-blocking sockets |
| **Graphical Panel** | `gui` | GTK control panel that launches the same load generator and parses results |
| **Demo Target** | `testserver` | Local TCP/HTTP target server for demonstrations and stall simulation |
| **Test Suite** | `tests/test.sh` | Automated Bash regression suite (16 repeatable test cases) |

---

## System Architecture

The system separates the user interface, core networking engine, target server, statistics modules, and automated verification into clean, modular components:

```text
┌─────────────────────┐        settings / args        ┌──────────────────────┐
│      GTK GUI        │ ────────────────────────────► │    Load Generator    │
│      (src/gui.c)    │ ◄──────────────────────────── │   (src/loadtest.c)   │
└─────────────────────┘   stdout key=value + progress └──────────┬───────────┘
                                                                 │ TCP / HTTP
                                                                 ▼
                                                      ┌──────────────────────┐
                                                      │    Target Server     │
                                                      │ (testserver / host)  │
                                                      └──────────────────────┘
