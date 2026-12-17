#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include "policy.h"

#define ALPHA 0.5         /* weight of the newest run in the EMA */
#define DEFAULT_PRED 1.0  /* seconds, for a command never seen before */
#define AGING_SEC 1.0     /* each second waiting gains one priority level */
#define HIST_SIZE 128

static policy_t current = POLICY_FIFO;

/* SJF history: one predicted runtime per command line */
typedef struct {
    char cmdline[256];
    double ema;
} hist_t;

static hist_t hist[HIST_SIZE];
static int hist_count = 0;
static int hist_next = 0; /* slot to overwrite when the table is full */

static hist_t *hist_find(const char *cmdline)
{
    for (int i = 0; i < hist_count; i++)
        if (strcmp(hist[i].cmdline, cmdline) == 0)
            return &hist[i];
    return NULL;
}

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

/* Read a leading "nice -n N" and remove it, so the value is applied only once */
static void read_nice(job_t *job)
{
    simple_cmd_t *c = &job->pl.cmds[0];

    if (c->argc < 4 || strcmp(c->argv[0], "nice") != 0 ||
        strcmp(c->argv[1], "-n") != 0)
        return;

    char *end;
    long n = strtol(c->argv[2], &end, 10);
    if (end == c->argv[2] || *end != '\0')
        return; /* not a number: let the real nice report the error */

    if (n < -20) n = -20;
    if (n > 19)  n = 19;
    job->nice = (int)n;

    /* Shift argv left by 3, including the final NULL */
    for (int i = 3; i <= c->argc; i++)
        c->argv[i - 3] = c->argv[i];
    c->argc -= 3;
}

void policy_on_submit(job_t *job)
{
    read_nice(job);

    hist_t *h = hist_find(job->cmdline);
    job->predicted = h ? h->ema : DEFAULT_PRED;
}

double policy_key(const job_t *job, double now)
{
    switch (current) {
    case POLICY_SJF:
        return job->predicted;
    case POLICY_PRIORITY:
        /* Lower nice goes first; waiting lowers the key (aging) */
        return job->nice - (now - job->t_submit) / AGING_SEC;
    default:
        return job->t_submit; /* FIFO and Adaptive: arrival order */
    }
}

void policy_on_start(job_t *job)
{
    if (job->nice != 0 &&
        setpriority(PRIO_PGRP, job->pgid, job->nice) < 0)
        perror("schedlab: setpriority");
}

void policy_on_finish(const job_t *job)
{
    if (job->status != 0)
        return; /* failed runs say nothing about the real runtime */

    double actual = job->t_end - job->t_start;
    hist_t *h = hist_find(job->cmdline);

    if (h != NULL) {
        h->ema = ALPHA * actual + (1.0 - ALPHA) * h->ema;
        return;
    }

    h = &hist[hist_next];
    hist_next = (hist_next + 1) % HIST_SIZE;
    if (hist_count < HIST_SIZE)
        hist_count++;
    snprintf(h->cmdline, sizeof(h->cmdline), "%s", job->cmdline);
    h->ema = actual;
}
