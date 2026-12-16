#include <unistd.h>
#include "adaptive.h"
#include "sched.h"

static double target_ms = 50.0;
static int max_limit = 0;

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
}

void adaptive_report(double latency_ms)
{
    if (max_limit == 0)
        adaptive_start();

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
