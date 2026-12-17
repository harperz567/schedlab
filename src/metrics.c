#include <stdio.h>
#include <stdlib.h>
#include "metrics.h"
#include "policy.h"
#include <string.h>

static FILE *out = NULL;
static double t0 = 0; /* shell start time; all times are relative to it */
/*
static int job_count = 0;
static int fg_count = 0;
static double total_wait = 0;
static double total_run = 0;
static double total_turnaround = 0;
static double total_latency = 0;
*/

void metrics_init(void)
{
    t0 = now_sec();

    const char *path = getenv("SCHEDLAB_METRICS");
    if (path == NULL || *path == '\0')
        return; /* logging is off unless the variable is set */

    /* e = close-on-exec, so child processes do not inherit the file */
    out = fopen(path, "w+e");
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
    /*
    job_count++;
    total_wait += job->t_start - job->t_submit;
    total_run += job->t_end - job->t_start;
    total_turnaround += job->t_end - job->t_submit;
    */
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
    /*
    fg_count++;
    total_latency += latency_ms;
    */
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

/* read metrics csv and display  summary */
void metrics_stats(void)
{
    if (out == NULL) {
        printf("Metrics logging is not enabled\n");
        return;
    }

    int job_count = 0;
    int fg_count = 0;
    double total_wait = 0;
    double total_run = 0;
    double total_turnaround = 0;
    double total_latency = 0;

    char *line = NULL;
    size_t size = 0;

    fflush(out);
    rewind(out);

    /* skip csv header */
    getline(&line, &size, out);

    /* read each row and collect measurements */
    while (getline(&line, &size, out) != -1) {
        char *fields[11];
        char *row = line;
        int i;

        for (i = 0; i < 11; i++) {
            fields[i] = strsep(&row, ",");
            if (fields[i] == NULL)
                break;
        }

        if (i < 11)
            continue;

        if (strcmp(fields[0], "job") == 0) {
            job_count++;
            total_wait += atof(fields[7]);
            total_run += atof(fields[8]);
            total_turnaround += atof(fields[9]);
        } else if (strcmp(fields[0], "fg") == 0) {
            fg_count++;
            total_latency += atof(fields[10]);
        }
    }

    free(line);

    /* return to end so logging continues */
    fseek(out, 0, SEEK_END);

    printf("Background jobs completed: %d\n", job_count);

    if (job_count > 0) {
        printf("Average wait time: %.3f s\n",
               total_wait / job_count);
        printf("Average runtime: %.3f s\n",
               total_run / job_count);
        printf("Average turnaround time: %.3f s\n",
               total_turnaround / job_count);
    }

    printf("Foreground commands measured: %d\n", fg_count);

    if (fg_count > 0) {
        printf("Average foreground latency: %.3f ms\n",
               total_latency / fg_count);
    }
}
