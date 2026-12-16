#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "builtins.h"
#include "parser.h"
#include "exec.h"
#include "sched.h"
#include "policy.h"
#include "adaptive.h"
#include "metrics.h"

#define PROMPT "schedlab> "

/* Parsed line; static because it holds an 8 KB token buffer */
static pipeline_t pl;

/* Copy line without the trailing & and spaces, to name the job */
static void job_name(const char *line, char *out, size_t size)
{
    snprintf(out, size, "%s", line);
    size_t len = strlen(out);
    while (len > 0 && (out[len - 1] == ' ' || out[len - 1] == '\t' ||
                       out[len - 1] == '&'))
        out[--len] = '\0';
}

int main(int argc, char **argv)
{
    FILE *in = stdin;

    /* Usage: schedlab [batch_file] */
    if (argc > 2) {
        fprintf(stderr, "usage: %s [batch_file]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            perror("schedlab");
            return 1;
        }
    }

    /* Show the banner and prompt only when a person is typing */
    int interactive = (in == stdin) && isatty(STDIN_FILENO);
    int need_prompt = 1;

    char *line = NULL;
    size_t cap = 0;

    sched_init();
    metrics_init();

    if (interactive)
        printf("SchedLab shell\n");

    while (1) {
        /* Reap finished background jobs and start queued ones */
        sched_poll();

        if (interactive && need_prompt)
            fputs(PROMPT, stdout);
        fflush(stdout);
        need_prompt = 1;

        errno = 0;
        ssize_t len = getline(&line, &cap, in);
        if (len == -1) {
            if (errno == EINTR && !feof(in)) {
                /* SIGCHLD woke us up: handle it, then keep reading */
                clearerr(in);
                need_prompt = 0;
                continue;
            }
            /* EOF (Ctrl+D or end of file) or read error */
            if (interactive)
                printf("\n");
            break;
        }

        /* Strip the trailing newline */
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';

        if (parse_line(line, &pl) < 0)
            continue;

        /* Skip empty lines */
        if (pl.ncmds == 0)
            continue;

        /* Background job: hand it to the scheduler */
        if (pl.background) {
            char name[256];
            job_name(line, name, sizeof(name));
            sched_submit(&pl, name);
            continue;
        }

        /* A lone built-in runs inside the shell process */
        if (pl.ncmds == 1 && pl.outfile == NULL &&
            run_builtin(pl.cmds[0].argv))
            continue;

        /* Foreground command: time it for metrics and the Adaptive policy */
        fflush(stdout);
        if (policy_get() == POLICY_ADAPTIVE)
            adaptive_fg_start();
        double t0 = now_sec();
        run_pipeline(&pl);
        double latency_ms = (now_sec() - t0) * 1000.0;

        metrics_fg(latency_ms);
        if (policy_get() == POLICY_ADAPTIVE)
            adaptive_report(latency_ms);
    }

    /* Queued jobs would never run, so let every job finish first */
    sched_wait_all();
    metrics_close();

    free(line);
    if (in != stdin)
        fclose(in);
    return 0;
}
