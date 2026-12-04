#!/bin/bash
# Command throughput: how many simple commands/second can the
# unmodified shell execute in batch mode, at a few batch sizes?
#
# Independent variable: N, the number of commands in the batch.
# Dependent variable:    commands/second.
#
# Usage: ./bench_throughput.sh   (run from the benchmarks/ directory)

set -u
cd "$(dirname "$0")"

SCHEDLAB=../schedlab
TRIALS=5
SIZES=(100 500 1000)
OUTDIR=trials
STAMP=$(date +%Y%m%d-%H%M%S)
OUTFILE="$OUTDIR/throughput_${STAMP}.csv"

mkdir -p "$OUTDIR"

if [ ! -x "$SCHEDLAB" ]; then
    echo "Error: $SCHEDLAB not found or not executable. Run 'make' in the repo root first." >&2
    exit 1
fi

gen_batch() {
    # $1 = N, $2 = output path. One trivial command per line.
    local n="$1" path="$2"
    : > "$path"
    for ((i = 0; i < n; i++)); do
        echo "true" >> "$path"
    done
}

echo "size,trial,seconds,commands_per_sec" > "$OUTFILE"

for n in "${SIZES[@]}"; do
    batchfile=$(mktemp)
    gen_batch "$n" "$batchfile"

    times=()
    for ((t = 1; t <= TRIALS; t++)); do
        start=$EPOCHREALTIME
        "$SCHEDLAB" "$batchfile" > /dev/null
        end=$EPOCHREALTIME
        elapsed=$(awk -v a="$start" -v b="$end" 'BEGIN { printf "%.6f", b - a }')
        cps=$(awk -v n="$n" -v e="$elapsed" 'BEGIN { printf "%.2f", n / e }')
        echo "$n,$t,$elapsed,$cps" >> "$OUTFILE"
        times+=("$elapsed")
        echo "  N=$n trial=$t: ${elapsed}s (${cps} cmd/s)"
    done

    rm -f "$batchfile"
done

echo
echo "Raw data: $OUTFILE"

# Summary: mean +/- stddev of commands/sec, per size
echo
echo "Summary (commands/sec, mean +/- stddev):"
awk -F, 'NR>1 { sum[$1]+=$4; sumsq[$1]+=$4*$4; n[$1]++ }
END {
    for (s in sum) {
        mean = sum[s]/n[s]
        var = sumsq[s]/n[s] - mean*mean
        if (var < 0) var = 0
        printf "  N=%-6s mean=%.2f stddev=%.2f\n", s, mean, sqrt(var)
    }
}' "$OUTFILE" | sort -t= -k2 -n
