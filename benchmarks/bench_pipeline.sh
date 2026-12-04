#!/bin/bash
# Pipeline throughput: how does execution speed change as pipeline
# depth grows? Each extra stage is another `cat`, so the work done is
# constant and only the fork/exec/pipe overhead scales with depth.
#
# Independent variable: pipeline depth (1, 2, 4, 8 stages).
# Dependent variable:    pipelines/second.
#
# Usage: ./bench_pipeline.sh   (run from the benchmarks/ directory)

set -u
cd "$(dirname "$0")"

SCHEDLAB=../schedlab
TRIALS=5
DEPTHS=(1 2 4 8)
REPS_PER_TRIAL=200   # pipeline executions per trial
OUTDIR=trials
STAMP=$(date +%Y%m%d-%H%M%S)
OUTFILE="$OUTDIR/pipeline_${STAMP}.csv"

mkdir -p "$OUTDIR"

if [ ! -x "$SCHEDLAB" ]; then
    echo "Error: $SCHEDLAB not found or not executable. Run 'make' in the repo root first." >&2
    exit 1
fi

make_pipeline() {
    # Builds "echo x | cat | cat ... | wc -l" with $1 total stages
    # (echo + (depth-2) cats + wc, minimum depth 1 = just "echo x").
    local depth="$1"
    if [ "$depth" -eq 1 ]; then
        echo "echo x"
        return
    fi
    local line="echo x"
    for ((i = 0; i < depth - 2; i++)); do
        line="$line | cat"
    done
    line="$line | wc -l"
    echo "$line"
}

gen_batch() {
    # $1 = depth, $2 = reps, $3 = output path
    local depth="$1" reps="$2" path="$3"
    local pipeline
    pipeline=$(make_pipeline "$depth")
    : > "$path"
    for ((i = 0; i < reps; i++)); do
        echo "$pipeline" >> "$path"
    done
}

echo "depth,trial,seconds,pipelines_per_sec" > "$OUTFILE"

for depth in "${DEPTHS[@]}"; do
    batchfile=$(mktemp)
    gen_batch "$depth" "$REPS_PER_TRIAL" "$batchfile"

    for ((t = 1; t <= TRIALS; t++)); do
        start=$EPOCHREALTIME
        "$SCHEDLAB" "$batchfile" > /dev/null
        end=$EPOCHREALTIME
        elapsed=$(awk -v a="$start" -v b="$end" 'BEGIN { printf "%.6f", b - a }')
        pps=$(awk -v n="$REPS_PER_TRIAL" -v e="$elapsed" 'BEGIN { printf "%.2f", n / e }')
        echo "$depth,$t,$elapsed,$pps" >> "$OUTFILE"
        echo "  depth=$depth trial=$t: ${elapsed}s (${pps} pipe/s)"
    done

    rm -f "$batchfile"
done

echo
echo "Raw data: $OUTFILE"

echo
echo "Summary (pipelines/sec, mean +/- stddev):"
awk -F, 'NR>1 { sum[$1]+=$4; sumsq[$1]+=$4*$4; n[$1]++ }
END {
    for (d in sum) {
        mean = sum[d]/n[d]
        var = sumsq[d]/n[d] - mean*mean
        if (var < 0) var = 0
        printf "  depth=%-3s mean=%.2f stddev=%.2f\n", d, mean, sqrt(var)
    }
}' "$OUTFILE" | sort -t= -k2 -n
