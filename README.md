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

## Current Status (Sprint 3 — Functional Base Shell)
- Interactive REPL loop and non-interactive batch mode (`./schedlab <file>`)
- Parser supporting quotes and unspaced operators (`|`, `>`, `>>`, `&`)
- External command execution via `fork`, `execvp`, and `waitpid`
- Multi-stage pipelines of arbitrary length (`cmd1 | cmd2 | cmd3`)
- Output redirection (`>` truncate and `>>` append) in `src/redirect.c`
- Built-in commands (`exit`, `cd`, `pwd`, plus research extension stubs) in `src/builtins.c`
- Graceful error handling for unknown commands, invalid files, and failed system calls
- Automated black-box benchmarking rig in `benchmarks/`
- *(Background job queuing and scheduling policies are scheduled for Sprint 4)*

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

## Contribution Tracker
[Link to Google Sheet](https://docs.google.com/spreadsheets/d/1U75AtD1Ld3LIVAopK35ak4NEgCMbWotQGiVuHr8OsYc/edit?gid=0#gid=0)

## Repository Structure
- `Makefile` — Build rules
- `src/main.c` — REPL loop and batch mode
- `src/parser.c`, `src/parser.h` — Command and pipeline parsing
- `src/exec.c`, `src/exec.h` — `fork`/`exec`/pipeline execution and error handling
- `src/redirect.c`, `src/redirect.h` — Output redirection (`>`, `>>`)
- `src/builtins.c`, `src/builtins.h` — Built-in commands
- `benchmarks/` — Automated benchmark scripts, README, and raw data (`benchmarks/trials/`)
- `docs/` — Project documents and compiled PDFs (`docs/paper-draft.pdf`)
- `docs/paper/` — IEEE LaTeX source, `references.bib`, and UML figures
- `docs/screenshots/` — Exploration screenshots

## Open-Source Code
No external open-source code is used so far. All code in `src/` was written by the team.
