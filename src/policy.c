#include <string.h>
#include "policy.h"

static policy_t current = POLICY_FIFO;

void policy_set(policy_t p) { current = p; }
policy_t policy_get(void) { return current; }

const char *policy_name(policy_t p)
{
    switch (p) {
    case POLICY_FIFO:     return "fifo";
    case POLICY_SJF:      return "sjf";
    case POLICY_PRIORITY: return "priority";
    case POLICY_ADAPTIVE: return "adaptive";
    }
    return "unknown";
}

int policy_parse(const char *name, policy_t *out)
{
    if (strcmp(name, "fifo") == 0)          *out = POLICY_FIFO;
    else if (strcmp(name, "sjf") == 0)      *out = POLICY_SJF;
    else if (strcmp(name, "priority") == 0) *out = POLICY_PRIORITY;
    else if (strcmp(name, "adaptive") == 0) *out = POLICY_ADAPTIVE;
    else return -1;
    return 0;
}

void policy_on_submit(job_t *job)
{
    /* TODO (Patrick): SJF - set job->predicted from the EMA history.
     * TODO (Patrick): Priority - set job->nice, e.g. from a leading nice -n N. */
    (void)job;
}

double policy_key(const job_t *job, double now)
{
    (void)now;
    /* FIFO and Adaptive: earliest arrival first.
     * TODO (Patrick): SJF uses job->predicted; Priority uses job->nice minus aging. */
    return job->t_submit;
}

void policy_on_start(job_t *job)
{
    /* TODO (Patrick): Priority - setpriority(PRIO_PGRP, job->pgid, job->nice). */
    (void)job;
}

void policy_on_finish(const job_t *job)
{
    /* TODO (Patrick): SJF - update the EMA for job->cmdline with t_end - t_start. */
    (void)job;
}
