#ifndef POLICY_H
#define POLICY_H

#include "sched.h"

typedef enum { POLICY_FIFO, POLICY_SJF, POLICY_PRIORITY, POLICY_ADAPTIVE } policy_t;

void policy_set(policy_t p);
policy_t policy_get(void);
const char *policy_name(policy_t p);

/* Parse fifo, sjf, priority, or adaptive. Returns 0 on success, -1 if unknown. */
int policy_parse(const char *name, policy_t *out);

/* Called once when a job is queued (e.g. predict runtime, read nice value). */
void policy_on_submit(job_t *job);

/* Sort key: the queued job with the smallest key starts next.
 * now lets Priority apply aging based on how long a job has waited. */
double policy_key(const job_t *job, double now);

/* Called in the parent right after a job's processes start (e.g. setpriority). */
void policy_on_start(job_t *job);

/* Called once when a job finishes (e.g. update the EMA history). */
void policy_on_finish(const job_t *job);

#endif
