#ifndef REPORT_H
#define REPORT_H
#include "common.h"
/* Print the results as key=value lines, plus error messages on stderr. */
void print_report(const config_t *cfg, const stats_t *st, double secs);
#endif
