#include <unistd.h>
#include <sys/time.h>
#include "adaptive.h"
#include "sched.h"
#include "policy.h"

#define IDLE_SEC 1.0 /* no foreground command for this long counts as idle */

static double target_ms = 50.0;
static int max_limit = 0;
static int fg_busy = 0;       /* a foreground command is running */
static double last_fg = 0;    /* when the last foreground command ended */
static double last_step = 0;  /* when N was last changed */

static int cores(void)
{
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 1;
}

void adaptive_set_target(double ms) { target_ms = ms; }
double adaptive_get_target(void) { return target_ms; }
int adaptive_get_max(void) { return max_limit; }

void adaptive_start(void)
{
    /* Upper bound: a limit far above the core count would let every
     * job run at once and remove the benefit. */
    max_limit = 2 * cores();

    int n = sched_get_limit();
    if (n == LIMIT_UNLIMITED || n > max_limit)
        sched_set_limit(cores());

    fg_busy = 0;
    last_fg = last_step = now_sec();

    /* Wake the shell once a second so idle recovery can run */
    struct itimerval it;
    it.it_interval.tv_sec = 1;
    it.it_interval.tv_usec = 0;
    it.it_value = it.it_interval;
    setitimer(ITIMER_REAL, &it, NULL);
}

void adaptive_fg_start(void)
{
    fg_busy = 1;
}

void adaptive_report(double latency_ms)
{
    if (max_limit == 0)
        adaptive_start();

    fg_busy = 0;
    last_fg = last_step = now_sec();

    int n = sched_get_limit();
    if (n == LIMIT_UNLIMITED)
        n = max_limit;

    if (latency_ms > target_ms) {
        /* Multiplicative decrease: back off fast when the foreground is slow */
        n = n / 2;
        if (n < 1)
            n = 1;
    } else if (n < max_limit) {
        /* Additive increase: probe slowly for more room */
        n = n + 1;
    }

    sched_set_limit(n);
}

void adaptive_tick(void)
{
    if (policy_get() != POLICY_ADAPTIVE || max_limit == 0 || fg_busy)
        return;

    double now = now_sec();
    if (now - last_fg < IDLE_SEC || now - last_step < IDLE_SEC)
        return;

    /* Idle recovery: no foreground work, so give the background more room */
    int n = sched_get_limit();
    if (n != LIMIT_UNLIMITED && n < max_limit)
        sched_set_limit(n + 1);
    last_step = now;
}
