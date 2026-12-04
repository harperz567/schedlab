import argparse
import csv
import os
import platform
import statistics
import subprocess
import time
from pathlib import Path


root = Path(__file__).resolve().parents[1]
shell = root / "schedlab"

parser = argparse.ArgumentParser()
parser.add_argument("--trials", type=int, default=5)
parser.add_argument("--output", required=True)
args = parser.parse_args()

if args.trials < 1:
    parser.error("trials must be at least 1")

output = Path(args.output)
output.mkdir(parents=True, exist_ok=False)

results = []


# run one workload multiple times
def measure(name, batch, count, unit, expected):
    values = []

    for trial in range(1, args.trials + 1):
        start = time.perf_counter()

        process = subprocess.run(
            [str(shell)],
            input=batch,
            text=True,
            capture_output=True,
            timeout=60
        )

        elapsed = time.perf_counter() - start

        if (process.returncode != 0 or process.stderr
                or process.stdout.split() != expected):
            raise RuntimeError(
                f"{name} failed: {process.stderr}"
            )

        if unit == "ms":
            value = elapsed * 1000
        else:
            value = count / elapsed

        values.append(value)

        results.append([
            name, trial, count, elapsed, value, unit
        ])

    mean = statistics.mean(values)
    deviation = statistics.stdev(values) if len(values) > 1 else 0

    print(f"{name}: {mean:.3f} +/- {deviation:.3f} {unit}")

    return [name, mean, deviation, unit]


# measure startup and shutdown
summary = [
    measure("startup", "", 1, "ms", [])
]

# compare different batch sizes
for count in [100, 500]:
    summary.append(
        measure(
            f"commands_{count}",
            "true\n" * count,
            count,
            "commands/sec",
            []
        )
    )

# compare different pipeline lengths
for depth in [2, 3]:
    command = "seq 1 1000 | " + "cat | " * (depth - 2) + "wc -l\n"

    summary.append(
        measure(
            f"pipeline_{depth}",
            command * 50,
            50,
            "pipelines/sec",
            ["1000"] * 50
        )
    )

# save individual trial results
with open(output / "raw.csv", "w", newline="") as file:
    writer = csv.writer(file)
    writer.writerow([
        "benchmark", "trial", "count",
        "seconds", "value", "unit"
    ])
    writer.writerows(results)

# save averages and standard deviations
with open(output / "summary.csv", "w", newline="") as file:
    writer = csv.writer(file)
    writer.writerow([
        "benchmark", "mean", "standard_deviation", "unit"
    ])
    writer.writerows(summary)

# record the testing environment
with open(output / "environment.txt", "w") as file:
    file.write(f"System: {platform.platform()}\n")
    file.write(f"CPU count: {os.cpu_count()}\n")
    file.write(f"Python: {platform.python_version()}\n")
    file.write(f"Trials: {args.trials}\n")

    commit = subprocess.check_output(
        ["git", "rev-parse", "HEAD"],
        cwd=root,
        text=True
    ).strip()

    file.write(f"Commit: {commit}\n")
