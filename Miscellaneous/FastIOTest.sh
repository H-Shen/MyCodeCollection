#!/usr/bin/env bash
# Usage: bash FastIOTest.sh [count=10000000] [runs=3]
set -euo pipefail
export LC_ALL=C
cd -- "$(dirname -- "$0")"

count=${1:-10000000}
runs=${2:-3}
[[ $count =~ ^[1-9][0-9]*$ && $runs =~ ^[1-9][0-9]*$ ]] || exit 2
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

"${CXX:-g++}" -std=c++23 -O2 -DFASTIO_BENCHMARK FastIO.cpp -o "$work/bench"
TIMEFORMAT='%3R'

measure() {
    local ns=$1 type=$2 direction=$3 i
    : > "$work/times"
    for ((i=0; i<runs; ++i)); do
        if [[ $direction == in ]]; then
            { time cat "$work/input" | "$work/bench" "$ns" "$type" "$count" > "$work/actual"; } 2> "$work/time"
        else
            { time "$work/bench" "$ns" "$type" "$count" | cat > "$work/actual"; } 2> "$work/time"
        fi
        cmp "$work/expected" "$work/actual"
        cat "$work/time" >> "$work/times"
    done
    sort -n "$work/times" | awk -v ns="$ns" '{a[NR]=$1} END {printf "%-12s %.3f\n",ns,(a[int((NR+1)/2)]+a[int((NR+2)/2)])/2}'
}

for type in int32 int64 double-fixed double-scientific; do
    "$work/bench" generate "$type" "$count" > "$work/input" 2> "$work/expected"
    printf '\n%s (%s values, stdin pipe)\n' "$type" "$count"
    printf '%-12s %s\n' Namespace Median_s
    if [[ $type == double-* ]]; then
        for ns in DoubleIO cin-fast; do measure "$ns" "$type" in; done
    else
        for ns in IO FastIO FasterIO; do measure "$ns" "$type" in; done
    fi
done

printf '\ndouble output (%s values, fixed 9 decimals, stdout pipe)\n' "$count"
printf '%-12s %s\n' Namespace Median_s
"$work/bench" cout-fast double-fixed "$count" > "$work/expected"
for ns in DoubleIO-out cout-fast; do measure "$ns" double-fixed out; done

# Limit string workloads to 500000 values to keep long-string files manageable.
if ((count > 500000)); then count=500000; fi
for type in string-short string-long string-line; do
    "$work/bench" generate "$type" "$count" > "$work/input" 2> "$work/expected"
    printf '\n%s (%s values, stdin pipe)\n' "$type" "$count"
    printf '%-12s %s\n' Namespace Median_s
    for ns in StringIO cin-fast; do measure "$ns" "$type" in; done
    if [[ $type == string-line ]]; then continue; fi
    printf '\n%s output (%s values, stdout pipe)\n' "$type" "$count"
    printf '%-12s %s\n' Namespace Median_s
    "$work/bench" cout-fast "$type" "$count" > "$work/expected"
    for ns in StringIO-out cout-fast; do measure "$ns" "$type" out; done
done

printf '\nmixed input (%s records, stdin pipe)\n' "$count"
printf '%-12s %s\n' Namespace Median_s
"$work/bench" generate mixed "$count" > "$work/input" 2> "$work/expected"
for ns in FasterIO cin-fast; do measure "$ns" mixed in; done

printf '\nmixed output (%s records, stdout pipe)\n' "$count"
printf '%-12s %s\n' Namespace Median_s
"$work/bench" cout-fast mixed "$count" > "$work/expected"
for ns in FasterIO-out cout-fast; do measure "$ns" mixed out; done
