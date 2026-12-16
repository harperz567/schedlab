#ifndef SCHED_H
#define SCHED_H

#include <sys/types.h>
#include "parser.h"

#define MAX_JOBS 256
#define LIMIT_UNLIMITED 0  /* setconcurrency 0 = no limit, like bash */

typedef enum { JOB_FREE, JOB_QUEUED, JOB_RUNNING, JOB_DONE } job_state_t;

/* One background job (a whole pipeline started with &) */
typedef struct {
    int id;                 /* job number shown to the user: [1], [2], ... */
    job_state_t state;
    char cmdline[256];      /* original text; the SJF history key */
    pipeline_t pl;          /* private copy of the parsed line */
    pid_t pids[MAX_CMDS];   /* one pid per pipeline stage */
    int npids;
    int nalive;             /* stages not reaped yet */
    pid_t pgid;             /* process group of the job */
    int nice;               /* priority hint (Priority policy) */
    double predicted;       /* predicted runtime in seconds (SJF policy) */
    double t_submit;        /* seconds on CLOCK_MONOTONIC */
    double t_start;
    double t_end;
    int status;             /* exit status of the last stage */
} job_t;

/* Seconds on a monotonic clock, for all timing in SchedLab */
double now_sec(void);

void sched_init(void);

/* Queue a background job. Returns its job id, or -1 on error. */
int sched_submit(const pipeline_t *pl, const char *cmdline);

/* Reap finished jobs and start queued ones. Call from the main loop. */
void sched_poll(void);

/* Block until no jobs are queued or running (wait built-in, exit). */
void sched_wait_all(void);

/* Print queued and running jobs (jobs built-in). */
void sched_print_jobs(void);

void sched_set_limit(int n);  /* LIMIT_UNLIMITED (0) = no limit */
int sched_get_limit(void);
int sched_running(void);
int sched_queued(void);

#endif
