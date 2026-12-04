#!/bin/bash
# Runs all three benchmarks and records the environment they ran in,
# so results in the paper can always be traced back to the exact
# machine and commit that produced them.
#
# Usage: ./run_all.sh   (run from the benchmarks/ directory)

set -u
cd "$(dirname "$0")"

OUTDIR=trials
mkdir -p "$OUTDIR"

{
    echo "# Benchmark environment"
    echo "date: $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "uname: $(uname -a)"
    echo "nproc: $(nproc)"
    if command -v git > /dev/null && git -C .. rev-parse HEAD > /dev/null 2>&1; then
        echo "git_commit: $(git -C .. rev-parse HEAD)"
        echo "git_branch: $(git -C .. rev-parse --abbrev-ref HEAD)"
    else
        echo "git_commit: (not a git checkout, or git not available)"
    fi
} > "$OUTDIR/env.txt"

echo "=== Command throughput ==="
./bench_throughput.sh
echo

echo "=== Pipeline throughput ==="
./bench_pipeline.sh
echo

echo "=== Startup latency ==="
./bench_startup.sh
echo

echo "Environment recorded in $OUTDIR/env.txt"
echo "All raw data is in $OUTDIR/ -- paste the summaries above into"
echo "docs/paper/sections/preliminary-results.tex, and env.txt's"
echo "contents into the Methodology section's Environment subsection."
