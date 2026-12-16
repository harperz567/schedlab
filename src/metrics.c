#include <stdio.h>
#include <stdlib.h>
#include "metrics.h"
#include "policy.h"

static FILE *out = NULL;
static double t0 = 0; /* shell start time; all times are relative to it */

void metrics_init(void)
{
    t0 = now_sec();

    const char *path = getenv("SCHEDLAB_METRICS");
    if (path == NULL || *path == '\0')
        return; /* logging is off unless the variable is set */

    /* e = close-on-exec, so child processes do not inherit the file */
    out = fopen(path, "we");
    if (out == NULL) {
        perror("schedlab: metrics");
        return;
    }
    setvbuf(out, NULL, _IOLBF, 0); /* flush every row */

    fprintf(out, "type,id,policy,limit,t_submit,t_start,t_end,"
                 "wait_s,run_s,turnaround_s,latency_ms,status,cmd\n");
}

/* Write the command text in quotes, replacing any double quote */
static void write_cmd(const char *s)
{
    fputc('"', out);
    for (; *s != '\0'; s++)
        fputc(*s == '"' ? '\'' : *s, out);
    fputc('"', out);
}

void metrics_job(const job_t *job)
{
    if (out == NULL)
        return;

    fprintf(out, "job,%d,%s,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,,%d,",
            job->id, policy_name(policy_get()), sched_get_limit(),
            job->t_submit - t0, job->t_start - t0, job->t_end - t0,
            job->t_start - job->t_submit,   /* wait time */
            job->t_end - job->t_start,      /* run time */
            job->t_end - job->t_submit,     /* turnaround */
            job->status);
    write_cmd(job->cmdline);
    fputc('\n', out);
}

void metrics_fg(double latency_ms)
{
    if (out == NULL)
        return;

    /* t_end column holds the time the foreground command finished */
    fprintf(out, "fg,,%s,%d,,,%.6f,,,,%.3f,,\n",
            policy_name(policy_get()), sched_get_limit(),
            now_sec() - t0, latency_ms);
}

void metrics_close(void)
{
    if (out != NULL) {
        fclose(out);
        out = NULL;
    }
}
