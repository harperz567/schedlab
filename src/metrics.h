#ifndef METRICS_H
#define METRICS_H

#include "sched.h"

/* Open the CSV log (path from SCHEDLAB_METRICS, or no logging if unset). */
void metrics_init(void);

/* One row per finished background job: wait time, turnaround, etc. */
void metrics_job(const job_t *job);

/* One row per foreground command: its latency in ms. */
void metrics_fg(double latency_ms);

void metrics_close(void);

void metrics_stats(void);
#endif
