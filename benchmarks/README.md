# SchedLab Benchmarks

External, black-box measurements of the **unmodified** (baseline) shell.
These are the control-group numbers Sprint 4 will compare the scheduled
(Adaptive/SJF/Priority) shell against, so re-run them again, unchanged,
once the extension exists.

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
described in the team chat). If batch mode's exact flag or invocation
changes, update `SCHEDLAB` and the `run_batch()` helper at the top of
each script — that is the only place the invocation is hardcoded.
