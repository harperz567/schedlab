#ifndef ADAPTIVE_H
#define ADAPTIVE_H

/* Foreground latency target in ms for the Adaptive policy (setlatency). */
void adaptive_set_target(double ms);
double adaptive_get_target(void);

/* Report one foreground command's latency; AIMD may change the limit N. */
void adaptive_report(double latency_ms);

#endif
