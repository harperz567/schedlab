# SchedLab Benchmarks

External, black-box measurements of the **unmodified** (baseline) shell.
These are the control-group numbers Sprint 4 compares the scheduled
(Adaptive/SJF/Priority) shell against. These benchmarks were rerun
unchanged on both the base and extended shells in Sprint 4.

An additional contention benchmark was introduced in Sprint 4 to
measure foreground latency and background job throughput under
different scheduling policies.

Everything here drives `./schedlab` through its normal batch-mode
interface (`./schedlab somefile.txt`) and times it from the outside with
wall-clock timestamps — nothing here depends on SchedLab's internal
source structure, so it should keep working across the parser/pipeline
refactors.

## Requirements
- A built `schedlab` binary (`make` in the repo root first).
- Bash 5+ (uses `$EPOCHREALTIME` for sub-second timing; Ubuntu 24.04 has
  this by default).
- `awk` (for mean/standard deviation; present on any Linux box).

## Running everything
```bash
cd benchmarks
./run_all.sh
```
This runs all three benchmarks, 5 trials each, and:
- prints a summary table (mean ± stddev) to the terminal
- writes every raw sample to `trials/*.csv` (never overwritten --
  timestamped filenames) so results can be re-analyzed later
- writes `trials/env.txt` with `uname -a`, core count, and the git
  commit hash, so results are tied to the exact code and machine they
  came from

You can also run one benchmark at a time:
```bash
./bench_throughput.sh   # command throughput
./bench_pipeline.sh     # pipeline throughput at increasing depth
./bench_startup.sh      # cold-start latency
```

## What each script measures

| Script | Metric | Independent variable | Unit |
|---|---|---|---|
| `bench_throughput.sh` | Command throughput | batch size N (100, 500, 1000) | commands/sec |
| `bench_pipeline.sh` | Pipeline throughput | pipeline depth (1, 2, 4, 8 stages) | pipelines/sec |
| `bench_startup.sh` | Startup latency | none (20 repeated cold starts) | ms per launch |

## Methodology notes
- 5 trials per configuration (20 for startup latency, since each launch
  *is* one sample rather than one trial averaging many commands).
- All trials for a given script run back-to-back on the same machine
  with nothing else intentionally running, so the environment is held
  constant across configurations.
- Raw per-trial numbers live in `trials/`; only the summarized mean and
  standard deviation go into the paper
  (`docs/paper/sections/preliminary-results.tex`) and
  `docs/paper/sections/methodology.tex` references this directory
  directly so the two stay in sync.

## Known limitation
These scripts assume `./schedlab somefile.txt` runs the file's
commands sequentially with no prompt and then exits (the batch mode


## Sprint 4: Contention Benchmark

The contention benchmark measures shell performance while
CPU-intensive background jobs are running. It compares unlimited
background execution against FIFO, SJF, Priority, and Adaptive
scheduling policies.

### Running the benchmark

From the root of the repository:

    python3 benchmarks/bench_contention.py

To compare FIFO, SJF, and Priority with a concurrency limit of 4:

    python3 benchmarks/bench_contention.py --configs fifo_n4 sjf_n4 priority_n4

Each configuration is tested with 5, 10, and 20 background
jobs across 5 trials. 2 jobs are run before each trial's measured workload, 
as a warm up followed by the background workload and 30 foreground commands.

### Metrics collected

- Mean foreground latency (ms)
- 95th percentile foreground latency (ms)
- Background job throughput (jobs/sec)
- Job wait time (s)
- Job turnaround time (s)
- Makespan (s)
- Jain's fairness index
- Total wall-clock time (s)

### CSV logging and stats command

Metrics logging can be enabled by setting the SCHEDLAB_METRICS
environment variable:

    SCHEDLAB_METRICS=metrics.csv ./schedlab

The stats command reads the CSV file and displays the number
of completed background jobs, average wait time, runtime,
turnaround time, and average foreground command latency.

### Experimental results

Raw contention benchmark data, trial summaries, and environment
information are stored in benchmarks/trials/contention/.

The original Sprint 3 benchmarks were also rerun on both the
base and extended shells in the same environment to measure
the overhead introduced by the scheduling extension. These
results are stored in benchmarks/trials/s3_rerun/.
If batch mode's exact flag or invocation changes, update 
`SCHEDLAB` and the `run_batch()` helper at the top of
each script — that is the only place the invocation is hardcoded.
