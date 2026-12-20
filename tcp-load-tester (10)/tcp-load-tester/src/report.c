/* Final report: key=value lines and explanatory error messages. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "report.h"

void print_report(const config_t *cfg, const stats_t *st, double secs) {
    printf("progress=%ld/%ld\n", st->done, cfg->total);
    printf("interrupted=%d\ncompleted=%ld\nsuccess=%ld\n", (int)stop, st->done, st->ok);
    printf("err_connect=%ld\nerr_timeout=%ld\nerr_io=%ld\nerr_response=%ld\n", st->errs[E_CONNECT],
           st->errs[E_TIMEOUT], st->errs[E_IO], st->errs[E_RESPONSE]);
    printf("error_rate_pct=%.2f\n", st->done ? 100.0 * (st->done - st->ok) / st->done : 0);
    printf("duration_s=%.3f\nrequests_per_s=%.1f\n", secs, secs > 0 ? st->ok / secs : 0);
    printf("tx_bytes=%llu\nrx_bytes=%llu\nconnections=%ld\n", st->tx, st->rx, st->conn_n);
    printf("connect_avg_ms=%.3f\n", st->conn_n ? st->conn_sum / st->conn_n : 0);
    printf("latency_min_ms=%.3f\nlatency_avg_ms=%.3f\nlatency_stddev_ms=%.3f\nlatency_mean_ci95_ms=%.3f\n",
           st->ok ? st->H[0].min_us / 1e3 : 0, st->W.mean, welford_sd(&st->W), welford_ci95(&st->W));
    printf("latency_p50_ms=%.3f\nlatency_p95_ms=%.3f\nlatency_p99_ms=%.3f\nlatency_max_ms=%.3f\n",
           hist_pct(&st->H[0], 50), hist_pct(&st->H[0], 95), hist_pct(&st->H[0], 99), st->H[0].max_us / 1e3);
    if (cfg->rate) /* latency corrected for coordinated omission */
        printf("target_rate=%ld\nco_latency_p50_ms=%.3f\nco_latency_p95_ms=%.3f\nco_latency_p99_ms=%.3f\nco_"
               "latency_max_ms=%.3f\n",
               cfg->rate, hist_pct(&st->H[1], 50), hist_pct(&st->H[1], 95), hist_pct(&st->H[1], 99),
               st->H[1].max_us / 1e3);
    if (st->sockfail)
        fprintf(stderr,
                "error: could not create %ld sockets (%s). Lower the concurrency or raise the limit with "
                "'ulimit -n'.\n",
                st->sockfail, strerror(st->sock_errno));
    else if (st->done > 0 && st->errs[E_CONNECT] == st->done)
        fprintf(stderr,
                "error: cannot connect to %s:%s (port closed, nothing listening, or host unreachable)\n",
                cfg->host, cfg->port);
}
