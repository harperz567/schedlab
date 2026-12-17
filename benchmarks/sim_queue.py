#!/usr/bin/env python3
"""Simple model of SchedLab's job queue, used in the Analysis section.

It replays the contention benchmark's job mix (20 jobs that alternate long
and short, starting with a long one) through N slots, assuming every running
job has its own core and nothing else runs. It answers one question: how much
of the SJF vs. FIFO difference comes only from the order in which queued jobs
fill the slots?

Job lengths are the standalone times from the second contention session
(benchmarks/trials/contention/20261216-113547/env.txt).

Usage: python3 benchmarks/sim_queue.py
"""
import heapq

LONG_S = 1.596   # long job, run alone
SHORT_S = 0.583  # short job, run alone
SLOTS = 4        # concurrency limit N
JOBS = 20


def simulate(policy):
    jobs = [(i, LONG_S if i % 2 == 0 else SHORT_S) for i in range(JOBS)]
    running = []   # finish times of running jobs
    starts = {}

    # The first N jobs start as soon as they are submitted, in submit order.
    for job_id, length in jobs[:SLOTS]:
        heapq.heappush(running, length)
        starts[job_id] = 0.0
    queue = jobs[SLOTS:]

    # Each time a slot frees up, the policy picks the next queued job.
    while queue:
        now = heapq.heappop(running)
        if policy == "sjf":
            queue.sort(key=lambda job: (job[1], job[0]))
        job_id, length = queue.pop(0)
        starts[job_id] = now
        heapq.heappush(running, now + length)

    makespan = max(running)
    mean_wait = sum(starts.values()) / JOBS
    return makespan, mean_wait


if __name__ == "__main__":
    results = {p: simulate(p) for p in ("fifo", "sjf")}
    for policy, (makespan, wait) in results.items():
        print(f"{policy:5s} makespan {makespan:.2f} s  "
              f"throughput {JOBS / makespan:.2f} jobs/s  mean wait {wait:.2f} s")
    (m_f, w_f), (m_s, w_s) = results["fifo"], results["sjf"]
    print(f"SJF vs FIFO: throughput {100 * (m_f / m_s - 1):+.0f}%, "
          f"mean wait {100 * (w_s / w_f - 1):+.0f}%")
