# SchedLab – System Architecture

SchedLab extends a standard UNIX shell with a scheduling layer for background jobs. Instead of starting every `&` job immediately, the shell enforces a concurrency limit **N** (`setconcurrency N`, where 0 means no limit) and uses a scheduling policy (FIFO, SJF, Priority, or Adaptive) to choose which queued job starts when a slot opens.

## Components

| Component | Responsibility |
|---|---|
| Shell REPL | Reads input in interactive or batch mode, times foreground commands |
| Parser | Turns a command line into a pipeline (commands, output file, background flag) |
| Executor | Runs pipelines with fork, pipe, dup2, and exec |
| Built-ins | cd, pwd, exit, wait, jobs, setconcurrency, setpolicy, setlatency, stats |
| Scheduler | Job table, limit N, dispatch, and reaping (`src/sched.c`) |
| Policies | Sort key for FIFO, SJF, Priority, and Adaptive (`src/policy.c`) |
| History table | EMA of past runtimes per command, used by SJF |
| Signal handlers | SIGCHLD and SIGALRM only set flags; the main loop does the work |
| Adaptive controller | AIMD loop and idle recovery for N (`src/adaptive.c`) |
| Metrics logger | Writes per-job and per-foreground-command rows to CSV (`src/metrics.c`) |

## Critical Path 1: Submitting a Background Job

```mermaid
sequenceDiagram
    actor User
    participant Shell as Shell REPL
    participant Parser
    participant Sched as Scheduler
    participant Policy
    participant Kernel as OS Kernel
    participant Child as Child Processes

    User->>Shell: types "./work.sh &"
    Shell->>Parser: parse_line(line)
    Parser-->>Shell: pipeline (background = true)
    Shell->>Sched: sched_submit(pipeline, name)
    Sched->>Sched: copy pipeline into job table, record submit time
    Sched->>Policy: policy_on_submit(job)
    Note over Policy: SJF: predicted runtime from EMA history<br/>Priority: read and strip nice -n N
    alt running jobs below limit N (or N = 0)
        loop while a slot is free and jobs are queued
            Sched->>Policy: policy_key(job, now) for each queued job
            Policy-->>Sched: keys
            Note over Sched: linear scan picks the smallest key<br/>FIFO and Adaptive: submit time<br/>SJF: predicted runtime<br/>Priority: nice minus seconds waited
            Sched->>Kernel: fork() for each pipeline stage
            Kernel->>Child: start child processes
            Child->>Child: setpgid(), dup2(), execvp()
            Sched->>Kernel: setpgid() in the parent too, to avoid a race
            Sched->>Policy: policy_on_start(job)
            Note over Policy: Priority: setpriority(PRIO_PGRP, pgid, nice)
        end
        Shell-->>User: [1] pgid
    else limit N reached
        Shell-->>User: [1] queued
    end
    Shell-->>User: prompt returns immediately
```

## Critical Path 2: Job Completion and Dispatch

```mermaid
sequenceDiagram
    participant Child as Child Process
    participant Kernel as OS Kernel
    participant Handler as SIGCHLD Handler
    participant Loop as Main Loop
    participant Sched as Scheduler
    participant Policy
    participant Metrics as Metrics Logger (CSV)

    Child->>Kernel: exit(status)
    Kernel->>Handler: deliver SIGCHLD
    Handler->>Handler: child_flag = 1
    Note over Handler: only sets a flag (async-signal-safe)
    Kernel-->>Loop: blocked getline, waitpid, or sigsuspend returns with EINTR
    Note over Kernel,Loop: handlers are installed without SA_RESTART
    Loop->>Sched: sched_poll()
    Sched->>Sched: clear child_flag
    loop each running job and each of its stages
        Sched->>Kernel: waitpid(pid, WNOHANG)
        Kernel-->>Sched: reaped, or still running
    end
    Note over Sched,Kernel: never waitpid(-1), so foreground children are not stolen
    opt all stages of a job are reaped
        Sched->>Sched: record end time, running -= 1
        Sched->>Policy: policy_on_finish(job)
        Note over Policy: SJF: EMA = 0.5 x actual + 0.5 x old
        Sched->>Metrics: log wait, run, and turnaround time
    end
    loop while running below N and the queue is not empty
        Sched->>Sched: linear scan for the smallest policy key
        Sched->>Kernel: fork(), execvp()
    end
```

## Critical Path 3: Adaptive Concurrency Control (AIMD and Idle Recovery)

```mermaid
sequenceDiagram
    actor User
    participant Loop as Main Loop
    participant Kernel as OS Kernel
    participant AIMD as Adaptive Controller
    participant Sched as Scheduler
    participant Metrics as Metrics Logger

    User->>Loop: setpolicy adaptive
    Loop->>AIMD: adaptive_start()
    AIMD->>Sched: N = core count, max = 2 x core count
    AIMD->>Kernel: setitimer(1 s, repeating)
    User->>Loop: setlatency 5
    User->>Loop: types "ls"
    Loop->>AIMD: adaptive_fg_start()
    Loop->>Kernel: fork(), execvp("ls"), waitpid()
    Kernel-->>Loop: foreground command finished
    Loop->>Loop: latency = now - t0
    Loop->>Metrics: log latency and current N
    Loop->>AIMD: adaptive_report(latency)
    alt latency above target
        AIMD->>Sched: N = max(1, N / 2)
        Note over Sched: running jobs are not killed
    else latency at or below target
        AIMD->>Sched: N = min(N + 1, max)
        Sched->>Sched: dispatch queued jobs into the new slots
    end
    Note over User,Sched: later, the user stops typing
    loop every second
        Kernel-->>Loop: SIGALRM sets tick_flag and wakes the loop
        Loop->>AIMD: adaptive_tick()
        opt no foreground command for 1 s and N below max
            AIMD->>Sched: N = N + 1 (idle recovery)
            Sched->>Sched: dispatch queued jobs
        end
    end
```

## Revision History

- **Sprint 1:** first version of the three diagrams, based on the proposal.
- **Sprint 2:** reviewed after the literature review. The control flow was still accurate, so no diagram changed.
- **Sprint 4:** updated to the final implementation.
  - The policy queue is no longer a min-heap. Priority aging changes keys over time, so the scheduler scans the queued jobs and picks the smallest key at dispatch time.
  - The SIGCHLD handler only sets a flag. The main loop reaps each job's processes with `waitpid(pid, WNOHANG)` instead of `waitpid(-1)`, so it never reaps a foreground child.
  - Signal handlers are installed without `SA_RESTART`, so free slots are refilled even while the shell waits for input.
  - The Adaptive policy now has a start value and an upper bound for N, and an idle recovery step driven by a one-second SIGALRM timer, added after testing showed N could stay low once the user stopped typing.
