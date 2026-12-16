#ifndef ADAPTIVE_H
#define ADAPTIVE_H

/* Foreground latency target in ms for the Adaptive policy (setlatency). */
void adaptive_set_target(double ms);
double adaptive_get_target(void);

/* Called when the Adaptive policy is selected: sets the upper bound
 * and a starting limit. */
void adaptive_start(void);

/* Upper bound on N used by the Adaptive policy. */
int adaptive_get_max(void);

/* Report one foreground command's latency; AIMD updates the limit N. */
void adaptive_report(double latency_ms);

#endif
