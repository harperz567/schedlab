#!/bin/bash
# Startup latency: wall-clock time from launching the shell to it
# exiting on an empty/trivial session. Each launch is one sample
# (not an average of many commands like the other two benchmarks).
#
# Independent variable: none (repeated cold starts).
# Dependent variable:    milliseconds per launch.
#
# Usage: ./bench_startup.sh   (run from the benchmarks/ directory)

set -u
cd "$(dirname "$0")"

SCHEDLAB=../schedlab
LAUNCHES=20
OUTDIR=trials
STAMP=$(date +%Y%m%d-%H%M%S)
OUTFILE="$OUTDIR/startup_${STAMP}.csv"

mkdir -p "$OUTDIR"

if [ ! -x "$SCHEDLAB" ]; then
    echo "Error: $SCHEDLAB not found or not executable. Run 'make' in the repo root first." >&2
    exit 1
fi

# A batch file containing just "exit" -- the shell should start,
# run exit as its first and only command, and terminate immediately.
batchfile=$(mktemp)
echo "exit" > "$batchfile"

echo "trial,ms" > "$OUTFILE"

for ((t = 1; t <= LAUNCHES; t++)); do
    start=$EPOCHREALTIME
    "$SCHEDLAB" "$batchfile" > /dev/null
    end=$EPOCHREALTIME
    ms=$(awk -v a="$start" -v b="$end" 'BEGIN { printf "%.3f", (b - a) * 1000 }')
    echo "$t,$ms" >> "$OUTFILE"
    echo "  launch $t: ${ms} ms"
done

rm -f "$batchfile"

echo
echo "Raw data: $OUTFILE"

echo
echo "Summary (ms per launch, mean +/- stddev):"
awk -F, 'NR>1 { sum+=$2; sumsq+=$2*$2; n++ }
END {
    mean = sum/n
    var = sumsq/n - mean*mean
    if (var < 0) var = 0
    printf "  mean=%.3f stddev=%.3f (n=%d)\n", mean, sqrt(var), n
}' "$OUTFILE"
