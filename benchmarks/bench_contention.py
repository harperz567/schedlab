#!/usr/bin/env python3
"""
Contention benchmark for SchedLab (Sprint 4).

Runs CPU-bound background jobs while timing foreground commands, under
different scheduling configurations. Each trial is one batch-mode run of
./schedlab with SCHEDLAB_METRICS set, so the shell logs every foreground
latency and every background job's wait and run time to a CSV file.

The baseline is the unlimited configuration (setconcurrency 0), which
starts every background job at once, like bash.

Usage:
  python3 benchmarks/bench_contention.py
  python3 benchmarks/bench_contention.py --trials 1 --jobs 5 --configs unlimited fifo_n1
"""
import argparse
import csv
import os
import platform
import statistics
import subprocess
import time
from datetime import datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHELL = os.path.join(ROOT, "schedlab")
BURN_SRC = os.path.join(ROOT, "benchmarks", "cpu_burn.c")
BURN = os.path.join(ROOT, "benchmarks", "cpu_burn")

SHORT_ITERS = 200_000_000  # about 0.5 s alone on our VM
LONG_ITERS = 600_000_000   # about 1.6 s alone, 3x the short job
PROBES = 30                # foreground commands timed per trial
PROBE_CMD = "ls /usr/bin > /dev/null"
WARMUP_JOBS = 2            # job ids 1 and 2 are warm-up runs, not measured

CONFIGS = {
    "unlimited":   ["setpolicy fifo", "setconcurrency 0"],
    "fifo_n1":     ["setpolicy fifo", "setconcurrency 1"],
    "fifo_n2":     ["setpolicy fifo", "setconcurrency 2"],
    "fifo_n4":     ["setpolicy fifo", "setconcurrency 4"],
    "fifo_n8":     ["setpolicy fifo", "setconcurrency 8"],
    "adaptive_t5":  ["setconcurrency 0", "setlatency 5", "setpolicy adaptive"],
    "adaptive_t20": ["setconcurrency 0", "setlatency 20", "setpolicy adaptive"],
    "sjf_n4":      ["setpolicy sjf", "setconcurrency 4"],
    "priority_n4": ["setpolicy priority", "setconcurrency 4"],
}
DEFAULT_CONFIGS = ["unlimited", "fifo_n1", "fifo_n2", "fifo_n4", "fifo_n8",
                   "adaptive_t5", "adaptive_t20"]

METRICS = ["fg_mean_ms", "fg_p95_ms", "throughput_jobs_s", "makespan_s",
           "wait_mean_s", "turnaround_mean_s", "jain_fairness", "wall_s"]


def build():
    """Build the shell and the CPU burner so every run uses fresh binaries."""
    subprocess.run(["make", "-s", "-C", ROOT], check=True)
    subprocess.run(["gcc", "-O2", "-o", BURN, BURN_SRC], check=True)


def standalone_time(iters, reps=3):
    """Mean wall time of one cpu_burn run with nothing else running."""
    times = []
    for _ in range(reps):
        t = time.perf_counter()
        subprocess.run([BURN, str(iters)], check=True)
        times.append(time.perf_counter() - t)
    return statistics.mean(times)


def job_cmd(i, config):
    """Alternate long and short jobs, starting with a long one.
    For Priority runs, long jobs get nice 10 (lower priority)."""
    if i % 2 == 0:
        prefix = "nice -n 10 " if config.startswith("priority") else ""
        return f"{prefix}{BURN} {LONG_ITERS} &"
    return f"{BURN} {SHORT_ITERS} &"


def batch_text(config, njobs):
    lines = list(CONFIGS[config])
    # Warm-up: one long and one short job, so SJF has runtime history
    lines += [job_cmd(0, config), job_cmd(1, config), "wait"]
    # Measured load, then foreground probes while the load runs
    lines += [job_cmd(i, config) for i in range(njobs)]
    lines += [PROBE_CMD] * PROBES
    lines.append("wait")
    return "\n".join(lines) + "\n"


def run_trial(config, njobs, trial, outdir):
    tag = f"{config}_k{njobs}_t{trial}"
    batch = os.path.join(outdir, tag + ".batch")
    metrics = os.path.join(outdir, tag + ".csv")
    with open(batch, "w") as f:
        f.write(batch_text(config, njobs))

    env = dict(os.environ, SCHEDLAB_METRICS=metrics)
    t = time.perf_counter()
    subprocess.run([SHELL, batch], env=env, check=True, stdout=subprocess.DEVNULL)
    wall = time.perf_counter() - t
    return metrics, wall


def p95(values):
    s = sorted(values)
    return s[min(len(s) - 1, int(round(0.95 * (len(s) - 1))))]


def jain(xs):
    """Jain's fairness index: 1/n (unfair) to 1 (perfectly fair)."""
    return sum(xs) ** 2 / (len(xs) * sum(x * x for x in xs))


def analyze(metrics, wall, alone):
    fg, jobs = [], []
    with open(metrics) as f:
        for row in csv.DictReader(f):
            if row["type"] == "fg":
                fg.append(float(row["latency_ms"]))
            elif row["type"] == "job" and int(row["id"]) > WARMUP_JOBS:
                jobs.append(row)

    start = min(float(j["t_submit"]) for j in jobs)
    end = max(float(j["t_end"]) for j in jobs)
    makespan = end - start

    # Slowdown = turnaround / time the same job takes when run alone
    slowdowns = []
    for j in jobs:
        kind = "long" if str(LONG_ITERS) in j["cmd"] else "short"
        slowdowns.append(float(j["turnaround_s"]) / alone[kind])

    return {
        "fg_mean_ms": statistics.mean(fg),
        "fg_p95_ms": p95(fg),
        "throughput_jobs_s": len(jobs) / makespan,
        "makespan_s": makespan,
        "wait_mean_s": statistics.mean(float(j["wait_s"]) for j in jobs),
        "turnaround_mean_s": statistics.mean(float(j["turnaround_s"]) for j in jobs),
        "jain_fairness": jain(slowdowns),
        "wall_s": wall,
    }


def write_env(outdir, alone):
    commit = subprocess.run(["git", "-C", ROOT, "rev-parse", "--short", "HEAD"],
                            capture_output=True, text=True).stdout.strip()
    with open(os.path.join(outdir, "env.txt"), "w") as f:
        f.write(f"date: {datetime.now().isoformat()}\n")
        f.write(f"uname: {' '.join(platform.uname())}\n")
        f.write(f"nproc: {os.cpu_count()}\n")
        f.write(f"git_commit: {commit}\n")
        f.write(f"short job: {SHORT_ITERS} iterations, {alone['short']:.3f} s alone\n")
        f.write(f"long job: {LONG_ITERS} iterations, {alone['long']:.3f} s alone\n")
        f.write(f"probes: {PROBES} x {PROBE_CMD}\n")
        f.write("adaptive targets: 5 ms and 20 ms\n")


def write_summary(outdir, rows, configs, job_counts):
    with open(os.path.join(outdir, "trials.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["config", "jobs", "trial"] + METRICS)
        w.writeheader()
        w.writerows(rows)

    fields = ["config", "jobs", "n"] + [f"{m}_{s}" for m in METRICS for s in ("mean", "std")]
    with open(os.path.join(outdir, "summary.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        for njobs in job_counts:
            for config in configs:
                group = [r for r in rows if r["config"] == config and r["jobs"] == njobs]
                out = {"config": config, "jobs": njobs, "n": len(group)}
                for m in METRICS:
                    vals = [r[m] for r in group]
                    out[f"{m}_mean"] = round(statistics.mean(vals), 4)
                    out[f"{m}_std"] = round(statistics.stdev(vals), 4) if len(vals) > 1 else 0.0
                w.writerow(out)


def main():
    ap = argparse.ArgumentParser(description="SchedLab contention benchmark")
    ap.add_argument("--trials", type=int, default=5)
    ap.add_argument("--jobs", type=int, nargs="+", default=[5, 10, 20])
    ap.add_argument("--configs", nargs="+", default=DEFAULT_CONFIGS, choices=list(CONFIGS))
    args = ap.parse_args()

    build()
    stamp = datetime.now().strftime("%Y%m%d-%H%M%S")
    outdir = os.path.join(ROOT, "benchmarks", "trials", "contention", stamp)
    os.makedirs(outdir)

    print("measuring standalone job times...")
    alone = {"short": standalone_time(SHORT_ITERS), "long": standalone_time(LONG_ITERS)}
    print(f"short {alone['short']:.3f} s, long {alone['long']:.3f} s")
    write_env(outdir, alone)

    rows = []
    total = len(args.jobs) * len(args.configs) * args.trials
    done = 0
    for njobs in args.jobs:
        for config in args.configs:
            for trial in range(1, args.trials + 1):
                metrics, wall = run_trial(config, njobs, trial, outdir)
                r = analyze(metrics, wall, alone)
                r.update(config=config, jobs=njobs, trial=trial)
                rows.append(r)
                done += 1
                print(f"[{done}/{total}] {config:12s} k={njobs:2d} t={trial}  "
                      f"fg {r['fg_mean_ms']:7.1f} ms  "
                      f"thr {r['throughput_jobs_s']:.3f} jobs/s  "
                      f"fair {r['jain_fairness']:.3f}")
                time.sleep(1)  # let the machine settle between trials

    write_summary(outdir, rows, args.configs, args.jobs)
    print(f"done. results in {outdir}")


if __name__ == "__main__":
    main()
