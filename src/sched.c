#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "sched.h"
#include "policy.h"
#include "metrics.h"
#include "exec.h"
#include "adaptive.h"

static job_t jobs[MAX_JOBS];
static int next_id = 1;
static int limit = LIMIT_UNLIMITED;
static int nrunning = 0;
static int nqueued = 0;

/* Set by the SIGCHLD handler; read and cleared only in the main loop */
static volatile sig_atomic_t child_flag = 0;

/* Set by SIGALRM once a second while the Adaptive policy is active */
static volatile sig_atomic_t tick_flag = 0;

static void on_sigalrm(int sig)
{
    (void)sig;
    tick_flag = 1;
}

static void on_sigchld(int sig)
{
    (void)sig;
    child_flag = 1; /* async-signal-safe: no other work here */
}

double now_sec(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

void sched_init(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sigchld;
    sigemptyset(&sa.sa_mask);
    /* No SA_RESTART on purpose: a blocked getline or waitpid returns
     * with EINTR, so the main loop can start queued jobs right away. */
    sa.sa_flags = SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);

    /* SIGALRM drives Adaptive idle recovery, also without SA_RESTART */
    sa.sa_handler = on_sigalrm;
    sa.sa_flags = 0;
    sigaction(SIGALRM, &sa, NULL);
}

/* argv and outfile point into src->buf; move them into dst->buf */
static void copy_pipeline(pipeline_t *dst, const pipeline_t *src)
{
    memcpy(dst, src, sizeof(*dst));
    for (int c = 0; c < dst->ncmds; c++)
        for (int i = 0; i < dst->cmds[c].argc; i++)
            dst->cmds[c].argv[i] = dst->buf + (src->cmds[c].argv[i] - src->buf);
    if (src->outfile != NULL)
        dst->outfile = dst->buf + (src->outfile - src->buf);
}

static int slot_free(void)
{
    return limit == LIMIT_UNLIMITED || nrunning < limit;
}

static void start_job(job_t *job)
{
    nqueued--;
    fflush(stdout);
    job->npids = launch_pipeline(&job->pl, job->pids, 1);
    job->t_start = now_sec();

    if (job->npids == 0) {
        /* Nothing started (fork failed): count it as finished */
        job->state = JOB_DONE;
        job->status = -1;
        job->t_end = job->t_start;
        return;
    }

    job->nalive = job->npids;
    job->pgid = job->pids[0];
    job->state = JOB_RUNNING;
    nrunning++;
    policy_on_start(job);
}

/* Start queued jobs while slots are free, picking the smallest policy key */
static void dispatch(void)
{
    while (nqueued > 0 && slot_free()) {
        double now = now_sec();
        job_t *best = NULL;
        double best_key = 0;

        for (int i = 0; i < MAX_JOBS; i++) {
            job_t *j = &jobs[i];
            if (j->state != JOB_QUEUED)
                continue;
            double k = policy_key(j, now);
            if (best == NULL || k < best_key ||
                (k == best_key && j->t_submit < best->t_submit)) {
                best = j;
                best_key = k;
            }
        }
        if (best == NULL)
            break;
        start_job(best);
    }
}

/* Reap only background processes, so foreground children are never stolen */
static void reap(void)
{
    for (int i = 0; i < MAX_JOBS; i++) {
        job_t *job = &jobs[i];
        if (job->state != JOB_RUNNING)
            continue;

        for (int s = 0; s < job->npids; s++) {
            if (job->pids[s] <= 0)
                continue;
            int st;
            pid_t r = waitpid(job->pids[s], &st, WNOHANG);
            if (r == job->pids[s] || (r < 0 && errno == ECHILD)) {
                if (r > 0 && s == job->npids - 1)
                    job->status = WIFEXITED(st) ? WEXITSTATUS(st)
                                                : 128 + WTERMSIG(st);
                job->pids[s] = 0; /* mark this stage as reaped */
                job->nalive--;
            }
        }

        if (job->nalive == 0) {
            job->t_end = now_sec();
            job->state = JOB_DONE;
            nrunning--;
            policy_on_finish(job);
            metrics_job(job);
        }
    }
}

int sched_submit(const pipeline_t *pl, const char *cmdline)
{
    job_t *job = NULL;
    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].state == JOB_FREE || jobs[i].state == JOB_DONE) {
            job = &jobs[i];
            break;
        }
    }
    if (job == NULL) {
        fprintf(stderr, "schedlab: too many jobs\n");
        return -1;
    }

    memset(job, 0, sizeof(*job));
    job->id = next_id++;
    snprintf(job->cmdline, sizeof(job->cmdline), "%s", cmdline);
    copy_pipeline(&job->pl, pl);
    job->t_submit = now_sec();
    job->state = JOB_QUEUED;
    nqueued++;
    policy_on_submit(job);

    dispatch();

    if (job->state == JOB_RUNNING)
        printf("[%d] %d\n", job->id, job->pgid);
    else if (job->state == JOB_QUEUED)
        printf("[%d] queued\n", job->id);
    return job->id;
}

void sched_poll(void)
{
    if (tick_flag) {
        tick_flag = 0;
        adaptive_tick(); /* may raise N if the foreground has been idle */
    }
    if (child_flag) {
        child_flag = 0; /* clear first, so a new SIGCHLD is not missed */
        reap();
    }
    dispatch();
}

void sched_wait_all(void)
{
    sigset_t block, old;
    sigemptyset(&block);
    sigaddset(&block, SIGCHLD);
    sigaddset(&block, SIGALRM);

    while (nrunning > 0 || nqueued > 0) {
        sched_poll();
        if (nrunning == 0)
            continue;

        /* Sleep until the next SIGCHLD without missing one */
        sigprocmask(SIG_BLOCK, &block, &old);
        while (!child_flag && !tick_flag)
            sigsuspend(&old);
        sigprocmask(SIG_SETMASK, &old, NULL);
    }
}

void sched_print_jobs(void)
{
    double now = now_sec();
    for (int i = 0; i < MAX_JOBS; i++) {
        job_t *j = &jobs[i];
        if (j->state == JOB_RUNNING)
            printf("[%d] running %6.1fs  %s\n", j->id, now - j->t_start, j->cmdline);
        else if (j->state == JOB_QUEUED)
            printf("[%d] queued  %6.1fs  %s\n", j->id, now - j->t_submit, j->cmdline);
    }
    if (limit == LIMIT_UNLIMITED)
        printf("running %d, queued %d, limit unlimited\n", nrunning, nqueued);
    else
        printf("running %d, queued %d, limit %d\n", nrunning, nqueued, limit);
}

void sched_set_limit(int n)
{
    limit = n;
    dispatch(); /* a higher limit may free slots right away */
}

int sched_get_limit(void) { return limit; }
int sched_running(void) { return nrunning; }
int sched_queued(void) { return nqueued; }
