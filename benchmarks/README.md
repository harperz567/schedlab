# SchedLab Benchmarks

These benchmarks measure the performance of the base shell
before the scheduling extension is implemented.

## Running the benchmarks

From the root of the repository, run:

    make
    python3 benchmarks/benchmark.py --trials 5 --output benchmarks/trials/baseline

## Measurements

- startup: shell startup and shutdown latency in milliseconds
- commands_100: execution speed for 100 commands
- commands_500: execution speed for 500 commands
- pipeline_2: throughput for two-stage pipelines
- pipeline_3: throughput for three-stage pipelines

## Methodology

Each configuration runs five times under the same environment.
Timing is measured externally using Python's perf_counter.
The mean and standard deviation are calculated for each
configuration.

## Output Files

- raw.csv: individual trial measurements
- summary.csv: mean and standard deviation
- environment.txt: testing environment and Git commit

Background job scheduling will be evaluated separately
in Sprint 4 because it is not supported by the base shell.
