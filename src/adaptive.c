#include "adaptive.h"

static double target_ms = 50.0;

void adaptive_set_target(double ms) { target_ms = ms; }
double adaptive_get_target(void) { return target_ms; }

void adaptive_report(double latency_ms)
{
    /* TODO: AIMD step on the concurrency limit */
    (void)latency_ms;
}
