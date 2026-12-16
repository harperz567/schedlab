/*
 * cpu_burn: a fixed amount of CPU work, used as a background job.
 * Every run does the same work, so throughput can be compared fairly.
 * Usage: cpu_burn [iterations]
 */
#include <stdlib.h>

int main(int argc, char **argv)
{
    long n = (argc > 1) ? atol(argv[1]) : 100000000L;
    volatile unsigned long x = 0; /* volatile keeps the loop from being optimized away */

    for (long i = 0; i < n; i++)
        x += (unsigned long)i ^ (x >> 3);

    return 0;
}
