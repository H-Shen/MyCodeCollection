#!/usr/bin/env bash
# Usage: bash FastIOTest.sh [count=10000000] [runs=3]
set -euo pipefail
cd -- "$(dirname -- "$0")"

count=${1:-10000000}
runs=${2:-3}
[[ $count =~ ^[1-9][0-9]*$ && $runs =~ ^[1-9][0-9]*$ ]] || exit 2
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

"${CXX:-g++}" -std=c++23 -O2 -DFASTIO_BENCHMARK FastIO.cpp -o "$work/bench"
TIMEFORMAT='%3R'

for type in int32 int64; do
    "$work/bench" generate "$type" "$count" > "$work/input" 2> "$work/expected"
    printf '\n%s (%s integers, stdin pipe)\n' "$type" "$count"
    printf '%-12s %s\n' Namespace Median_s

    for ns in IO Temp FastIO FasterIO FastestIO; do
        for ((i=0; i<runs; ++i)); do
            { time cat "$work/input" | "$work/bench" "$ns" "$type" "$count" > "$work/actual"; } 2> "$work/time"
            cmp -s "$work/expected" "$work/actual"
            cat "$work/time"
        done | sort -n | awk -v ns="$ns" '{a[NR]=$1} END {printf "%-12s %.3f\n",ns,(a[int((NR+1)/2)]+a[int((NR+2)/2)])/2}'
    done
done
