#ifndef ADAPTIVE_H
#define ADAPTIVE_H

/* Foreground latency target in ms for the Adaptive policy (setlatency). */
void adaptive_set_target(double ms);
double adaptive_get_target(void);

/* Called when the Adaptive policy is selected: sets the upper bound,
 * a starting limit, and a one-second timer for idle recovery. */
void adaptive_start(void);

/* Upper bound on N used by the Adaptive policy. */
int adaptive_get_max(void);

/* Called right before a foreground command starts. */
void adaptive_fg_start(void);

/* Report one foreground command's latency; AIMD updates the limit N. */
void adaptive_report(double latency_ms);

/* Called once a second: if the foreground has been idle, raise N by 1. */
void adaptive_tick(void);

#endif
