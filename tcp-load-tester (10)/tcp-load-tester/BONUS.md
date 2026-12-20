# Bonus: two algorithmic extensions (C only, no GUI changes)

## 1. Coordinated-omission correction (open-loop load, option `-r RATE`)
**Problem.** A normal load generator sends the next request only after the previous one finished.
If the server freezes for 1 s, the tester also stops sending, so only ONE slow sample is recorded and
the p99 still looks great. This is "coordinated omission" (Gil Tene, *How NOT to Measure Latency*).

**Idea.** With `-r 200` request number *i* is *scheduled* at `t0 + i/200` seconds, whether or not the
server is ready. Each connection stores `sched` (when it should have started) and `start` (when it
really started). We record two latencies: `now - start` (`latency_*`) and `now - sched` (`co_latency_*`).
During a freeze, requests pile up and their corrected latency includes the waiting time.

**Where in the code.** `src/sched.c`: `due = t0 + started*1e3/rate` in `fill_slots`, and `poll_timeout`, which sleeps
until the next request is due. `sched` is stored in `conn_t` (`src/common.h`). The two `hist_add` calls are in
`conn_finish` (`src/conn.c`), and the `co_latency_*` lines are printed in `src/report.c`.

**Demo.** `build/testserver 8080 stall &` (pauses accepting for 1 s at the 20th connection), then
`build/loadtest -p 8080 -n 200 -r 200 -c 1 -t 5000`: measured p99 is about 0.3 ms, corrected p99 about 1000 ms.

## 2. Bounded-memory statistics (`src/hist.h`, `src/welford.h`)
**Log-linear histogram (HDR-histogram idea).** Instead of storing and sorting every latency, each value
(in microseconds) goes into a bucket: `e = floor(log2 v)` chooses the power of two, the next 4 bits choose
one of 16 sub-buckets. Memory is fixed (512 counters) for any number of requests and the relative error
is at most 1/16 (6.25%). A percentile is found by walking the buckets until the cumulative count reaches
the rank `ceil(p*n/100)`, and returning the bucket's upper bound (conservative). Functions: `hist_index`,
`hist_upper`, `hist_add`, `hist_pct`.

**Welford's algorithm.** One pass, numerically stable mean and variance:
`d = x - mean; mean += d/n; m2 += d*(x - mean)`; `sd = sqrt(m2/(n-1))`; 95% confidence interval of the mean
`1.96*sd/sqrt(n)`. Reported as `latency_stddev_ms` and `latency_mean_ci95_ms`.

## Tests
`tests/test_stats.c` compares histogram percentiles with exact sorted percentiles (error within 6.25%) and
Welford with the two-pass formula. `tests/test.sh` also checks that `-r 200 -n 100` takes about 0.5 s and that
the stall demo gives corrected p99 above 300 ms while measured p99 stays below 100 ms.

## Questions you should be able to answer
- Why does closed-loop testing hide server stalls? Why does using the scheduled time fix it?
- Why does `hist_index` use `63 - __builtin_clzll(v)`? What is the maximum error and why?
- Why does Welford's update use the updated mean in `m2`? Why n-1 in the variance?
- Why does the `poll` timeout depend on the next due time?
