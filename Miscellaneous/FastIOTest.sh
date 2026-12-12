#!/usr/bin/env bash
# Usage: bash FastIOTest.sh [count=10000000] [runs=3]
# Optional: BLAZINGIO_HEADER=/absolute/path/to/blazingio.min.hpp
# Optional: FETCH_BLAZINGIO=1 to fetch the pinned upstream header into a temp dir.
# Set CXX and CXXFLAGS to change the compiler/flags (default: g++ -O2).
set -euo pipefail
export LC_ALL=C
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
count=${1:-10000000}
runs=${2:-3}
[[ $count =~ ^[1-9][0-9]*$ && $runs =~ ^[1-9][0-9]*$ ]] || { echo 'count/runs must be positive integers' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
CXX=${CXX:-g++}
read -r -a flags <<< "${CXXFLAGS:--O2}"
"$CXX" -std=c++23 -Wall -Wextra "${flags[@]}" FastIOTest.cpp -o "$work/test"
backends=(mmap fread fastest unlocked locked stdio cin-fast cin)
header=${BLAZINGIO_HEADER:-}
revision=643a8f0e84fc82a3eeb0f4b9d2025c9e9c6aac77
if [[ ${FETCH_BLAZINGIO:-0} == 1 && -z $header ]]; then
    header="$work/blazingio.min.hpp"
    curl -fsSL "https://raw.githubusercontent.com/purplesyringa/blazingio/$revision/blazingio.min.hpp" -o "$header"
fi
if [[ -n $header ]]; then
    [[ -f $header ]] || { echo "missing BlazingIO header: $header" >&2; exit 2; }
    [[ $header == "$work/blazingio.min.hpp" ]] || cp -- "$header" "$work/blazingio.min.hpp"
    "$CXX" -std=c++23 "${flags[@]}" -DFASTIO_BLAZINGIO -I"$work" FastIOTest.cpp -o "$work/blazing"
    backends+=(blazingio)
    printf 'BlazingIO header SHA256: '; sha256sum "$work/blazingio.min.hpp"
else
    echo 'BlazingIO skipped (set FETCH_BLAZINGIO=1 or BLAZINGIO_HEADER).' >&2
fi
printf 'Compiler: '; "$CXX" --version | head -n 1
printf 'Input: real stdin pipe only; mmap label means FasterIO fread fallback.\nFlags: %s\nCount: %s; runs: %s\n' "${flags[*]}" "$count" "$runs"
printf 'CPU: '; awk -F': ' '/model name/{print $2; exit}' /proc/cpuinfo
printf '0 -1 -2147483648 2147483647 -9223372036854775808 9223372036854775807 18446744073709551615' > "$work/edges"
tr ' ' '\n' < "$work/edges" > "$work/expected_edges"; printf '\n' >> "$work/expected_edges"
for backend in mmap fread fastest unlocked locked; do
    "$work/test" self-test "$backend" < "$work/edges" > "$work/actual"
    cmp "$work/expected_edges" "$work/actual"
    cat "$work/edges" | "$work/test" self-test "$backend" > "$work/actual"
    cmp "$work/expected_edges" "$work/actual"
done
# Bash time includes initialization, page faults, generation (output), flush and exit.
# Pipe cases also include the producer/consumer; file and pipe are separate workloads.
TIMEFORMAT='%3R'
median() { sort -n "$1" | awk '{a[NR]=$1} END {if(NR%2) printf "%.3f",a[(NR+1)/2]; else printf "%.3f",(a[NR/2]+a[NR/2+1])/2}'; }
failed=0
for profile in int32 int64; do
    "$work/test" out cin-fast "$count" "$profile" > "$work/input"
    "$work/test" in cin-fast "$count" "$profile" < "$work/input" > "$work/checksum"
    "$work/test" out fastest "$count" "$profile" > "$work/actual"
    cmp "$work/input" "$work/actual"
    bytes=$(wc -c < "$work/input")
    printf '\nProfile: %s (%s bytes)\n' "$profile" "$bytes"
    printf '%-12s %-12s %12s %12s\n' backend workload median_s MiB/s
    for workload in input-pipe; do
        for backend in "${backends[@]}"; do
            exe="$work/test"; [[ $backend != blazingio ]] || exe="$work/blazing"
            : > "$work/times"
            ok=1
            for ((r=0;r<runs;r++)); do
                case $workload in
                    input-file) if ! { time "$exe" in "$backend" "$count" "$profile" < "$work/input" > "$work/actual"; } 2> "$work/time"; then ok=0; fi ;;
                    input-pipe) if ! { time cat "$work/input" | "$exe" pipe "$backend" "$count" "$profile" > "$work/actual"; } 2> "$work/time"; then ok=0; fi ;;
                    output-file) if ! { time "$exe" out "$backend" "$count" "$profile" > "$work/actual"; } 2> "$work/time"; then ok=0; fi ;;
                esac
                expected="$work/checksum"; [[ $workload != output-file ]] || expected="$work/input"
                if (( !ok )) || ! cmp -s "$expected" "$work/actual"; then ok=0; break; fi
                tail -n 1 "$work/time" >> "$work/times"
            done
            if (( !ok )); then printf '%-12s %-12s FAIL\n' "$backend" "$workload"; failed=1; continue; fi
            seconds=$(median "$work/times")
            rate=$(awk -v b="$bytes" -v s="$seconds" 'BEGIN {if(s>0) printf "%.1f",b/1048576/s; else printf "n/a"}')
            printf '%-12s %-12s %12s %12s\n' "$backend" "$workload" "$seconds" "$rate"
        done
    done
done
exit "$failed"
