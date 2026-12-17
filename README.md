# SchedLab: A Research Shell for Job Scheduling Experiments

**Comparing FIFO, SJF, Priority, and Adaptive Scheduling Policies in a UNIX Shell**

## Team
- Isobella Gordon — gordon.i@northeastern.edu
- Patrick Araujo — araujo.pa@northeastern.edu
- Xueyan Zhang — zhang.xueya@northeastern.edu

## Project Overview
SchedLab is a UNIX shell that limits concurrent background jobs and compares four scheduling policies to reduce foreground latency under heavy load.

## Research Question
Can a UNIX shell that limits concurrent background jobs reduce foreground command latency compared to unlimited execution (bash, zsh, fish)?

## Language
SchedLab is written in **C** (C11 with GNU extensions, compiled with gcc). We chose C because it maps directly to the POSIX process API (`fork`, `execvp`, `waitpid`, `pipe`, `dup2`, signals) used throughout OSTEP and most reference shell implementations.

## Build and Run
Requirements: Linux, gcc, and GNU make. Tested on Ubuntu 24.04.

```bash
make                    # build the schedlab binary
./schedlab              # start interactive shell
./schedlab batch.txt    # run commands from a file (batch mode)
make clean              # remove build files
```

Inside the interactive shell, type a command such as `ls -l | grep src | wc -l` or `echo hello > out.txt` and press Enter. Press `Ctrl+D` or type `exit` to quit.

### Using the scheduler (research extension)
A command ending in `&` becomes a background job. The scheduler starts at most N background jobs at once and queues the rest.

```bash
setconcurrency 4          # run at most 4 background jobs at once (0 = no limit, like bash)
setpolicy sjf             # fifo, sjf, priority, or adaptive
setlatency 20             # Adaptive policy: foreground latency target in ms
nice -n 10 ./long_job &   # Priority policy: a higher nice value starts later
jobs                      # list running and queued jobs
wait                      # wait for all background jobs
stats                     # summary of the metrics CSV (see below)
```

To log metrics, start the shell with `SCHEDLAB_METRICS=metrics.csv ./schedlab`. Each finished job and each foreground command adds one CSV row.

To reproduce the experiments, see [benchmarks/README.md](benchmarks/README.md).

## Current Status (Sprint 4: Final)
Base shell (Sprints 2 and 3):
- Interactive REPL loop and non-interactive batch mode (`./schedlab <file>`)
- Parser supporting quotes and unspaced operators (`|`, `>`, `>>`, `&`)
- External command execution via `fork`, `execvp`, and `waitpid`
- Multi-stage pipelines of arbitrary length (`cmd1 | cmd2 | cmd3`)
- Output redirection (`>` truncate and `>>` append) in `src/redirect.c`
- Built-in commands (`exit`, `cd`, `pwd`, plus research extension stubs) in `src/builtins.c`
- Graceful error handling for unknown commands, invalid files, and failed system calls
- Automated black-box benchmarking rig in `benchmarks/`

Research extension (Sprint 4), visible with `git diff v0.3-sprint3..v1.0-final`:
- Background job table and queue with a concurrency limit N, SIGCHLD reaping, and a `wait` built-in
- Four policies: FIFO, SJF (EMA of past runtimes), Priority (`nice -n N` with aging and `setpriority`), and Adaptive (AIMD on foreground latency, with one-second idle recovery)
- CSV metrics logging and a `stats` built-in
- Contention benchmark (`benchmarks/bench_contention.py`) and results in `benchmarks/trials/`

## Deliverables
**Sprint 1**
- [Team Bio](docs/team-bio.pdf)
- [Exploration Report](docs/exploration.md)
- [Research Proposal](docs/research-proposal.pdf)
- [System Architecture](docs/architecture.md)

**Sprint 2**
- [Annotated Bibliography](docs/bibliography.md)
- [Glossary](docs/glossary.md)
- [AI Reflection Log](docs/ai-reflections.md)

**Sprint 3**
- [IEEE Paper Draft (PDF)](docs/paper-draft.pdf)
- [IEEE Paper LaTeX Source](docs/paper/)
- [Benchmarking Rig & Baseline Data](benchmarks/README.md)
- [AI Reflection Log (Sprint 3)](docs/ai-reflections.md)

**Sprint 4**
- [Final IEEE Paper (PDF)](docs/paper-final.pdf)
- [IEEE Paper LaTeX Source](docs/paper/)
- [Benchmarks, Contention Benchmark, and Raw Data](benchmarks/README.md)
- [Cumulative AI Reflection Log](docs/ai-reflections.md)

## Contribution Tracker
[Link to Google Sheet](https://docs.google.com/spreadsheets/d/1U75AtD1Ld3LIVAopK35ak4NEgCMbWotQGiVuHr8OsYc/edit?gid=0#gid=0)

## Repository Structure
- `Makefile` — Build rules
- `src/main.c` — REPL loop and batch mode
- `src/parser.c`, `src/parser.h` — Command and pipeline parsing
- `src/exec.c`, `src/exec.h` — `fork`/`exec`/pipeline execution and error handling
- `src/redirect.c`, `src/redirect.h` — Output redirection (`>`, `>>`)
- `src/builtins.c`, `src/builtins.h` — Built-in commands
- `src/sched.c`, `src/sched.h` — Job table, queue, concurrency limit, dispatch, and reaping
- `src/policy.c`, `src/policy.h` — FIFO, SJF, and Priority sort keys
- `src/adaptive.c`, `src/adaptive.h` — Adaptive AIMD controller
- `src/metrics.c`, `src/metrics.h` — CSV metrics logging and `stats`
- `benchmarks/` — Automated benchmark scripts, README, and raw data (`benchmarks/trials/`)
- `benchmarks/sim_queue.py` — Simple queue model used in the paper's Analysis
- `docs/` — Project documents and compiled PDFs (`docs/paper-draft.pdf`, `docs/paper-final.pdf`)
- `docs/paper/` — IEEE LaTeX source, `references.bib`, and UML figures
- `docs/screenshots/` — Exploration screenshots

## Open-Source Code
No external open-source code is used. All code in `src/` was written by the team, with AI assistance described in [docs/ai-reflections.md](docs/ai-reflections.md) and in the paper's Methodology section.
