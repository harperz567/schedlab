#include <stdio.h>
#include <time.h>
#include "sched.h"
#include "policy.h"

static int limit = LIMIT_UNLIMITED;

double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void sched_init(void) {}

int sched_submit(const pipeline_t *pl, const char *cmdline)
{
    /* TODO: copy the job, queue it, start it if a slot is free */
    (void)pl;
    (void)cmdline;
    return -1;
}

void sched_poll(void) {}
void sched_wait_all(void) {}
void sched_print_jobs(void) {}

void sched_set_limit(int n) { limit = n; }
int sched_get_limit(void) { return limit; }
int sched_running(void) { return 0; }
int sched_queued(void) { return 0; }
