#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "builtins.h"
#include "sched.h"
#include "policy.h"
#include "adaptive.h"
#include "metrics.h"

/* Parse a whole string as a long. Returns 0 on success, -1 if invalid. */
static int parse_long(const char *s, long *out)
{
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0')
        return -1;
    *out = v;
    return 0;
}

/* handle built-in shell commands */

int run_builtin(char **argv)
{
    if (argv == NULL || argv[0] == NULL)
        return 0;

    if (strcmp(argv[0], "exit") == 0) {
        /* Let queued and running background jobs finish first */
        sched_wait_all();
        metrics_close();
        exit(0);
    }

    if (strcmp(argv[0], "cd") == 0) {
        const char *path = argv[1];

        if (argv[1] != NULL && argv[2] != NULL) {
            fprintf(stderr, "schedlab: cd: too many arguments\n");
            return 1;
        }

        if (path == NULL)
            path = getenv("HOME");

        if (path == NULL) {
            fprintf(stderr, "HOME not set\n");
        } else if (chdir(path) != 0) {
            perror("schedlab: cd");
        }

        return 1;
    }

    if (strcmp(argv[0], "pwd") == 0) {
        char *path = getcwd(NULL, 0);

        if (path == NULL) {
            perror("schedlab: pwd");
        } else {
            printf("%s\n", path);
            free(path);
        }

        return 1;
    }

    if (strcmp(argv[0], "setconcurrency") == 0) {
        long n;
        if (argv[1] == NULL) {
            int cur = sched_get_limit();
            if (cur == LIMIT_UNLIMITED)
                printf("concurrency limit: unlimited\n");
            else
                printf("concurrency limit: %d\n", cur);
        } else if (parse_long(argv[1], &n) < 0 || n < 0 || n > MAX_JOBS) {
            fprintf(stderr, "schedlab: setconcurrency: expected 0 to %d (0 = unlimited)\n",
                    MAX_JOBS);
        } else {
            sched_set_limit((int)n);
            if (n == 0)
                printf("concurrency limit set to unlimited\n");
            else
                printf("concurrency limit set to %ld\n", n);
        }
        return 1;
    }

    if (strcmp(argv[0], "setpolicy") == 0) {
        policy_t p;
        if (argv[1] == NULL) {
            printf("policy: %s\n", policy_name(policy_get()));
        } else if (policy_parse(argv[1], &p) < 0) {
            fprintf(stderr, "schedlab: setpolicy: expected fifo, sjf, priority, or adaptive\n");
        } else {
            policy_set(p);
            if (p == POLICY_ADAPTIVE)
                adaptive_start();
            printf("policy set to %s\n", policy_name(p));
        }
        return 1;
    }

    if (strcmp(argv[0], "setlatency") == 0) {
        long ms;
        if (argv[1] == NULL) {
            printf("latency target: %.0f ms\n", adaptive_get_target());
        } else if (parse_long(argv[1], &ms) < 0 || ms <= 0) {
            fprintf(stderr, "schedlab: setlatency: expected a positive number of ms\n");
        } else {
            adaptive_set_target((double)ms);
            printf("latency target set to %ld ms\n", ms);
        }
        return 1;
    }

    if (strcmp(argv[0], "jobs") == 0) {
        sched_print_jobs();
        return 1;
    }

    if (strcmp(argv[0], "wait") == 0) {
        sched_wait_all();
        return 1;
    }

    if (strcmp(argv[0], "stats") == 0) {
        /* TODO (Isobella): read the metrics CSV and print a summary */
        printf("stats not implemented yet\n");
        return 1;
    }

    return 0;
}
