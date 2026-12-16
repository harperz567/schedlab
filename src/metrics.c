#include "metrics.h"

void metrics_init(void) {}
void metrics_job(const job_t *job) { (void)job; }
void metrics_fg(double latency_ms) { (void)latency_ms; }
void metrics_close(void) {}
