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

# Generate the benchmark driver in the temporary directory.
cat > "$work/benchmark.cpp" <<'FASTIO_BENCHMARK_CPP'
// Standalone benchmark for FastIO.cpp. Optional independent BlazingIO baseline:
// compile again with -DFASTIO_BLAZINGIO and upstream blazingio.min.hpp.
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <charconv>
#include <cinttypes>
#include <sys/stat.h>
#include <unistd.h>
#ifdef FASTIO_BLAZINGIO
#include <blazingio.min.hpp>
#else
#include "FastIO.cpp"
#endif

template<typename T>
static T next_value(std::mt19937_64 &rng, size_t i) {
    if (i < 5) {
        constexpr T edges[] = {0, 1, -1, std::numeric_limits<T>::min(), std::numeric_limits<T>::max()};
        return edges[i];
    }
    return std::bit_cast<T>(static_cast<std::make_unsigned_t<T>>(rng()));
}

template<typename T>
static int run_input(size_t n, auto read_one) {
    uint64_t checksum = 0;
    for (size_t i = 0; i < n; ++i) {
        T x = 0;
        if (!read_one(x)) {
            std::fprintf(stderr, "input failed at %zu\n", i);
            return 1;
        }
        checksum = checksum * 0x9e3779b185ebca87ULL + static_cast<uint64_t>(x);
    }
    std::printf("%zu %" PRIu64 "\n", n, checksum);
    return 0;
}

template<typename T>
static int run_output(size_t n, auto write_one, auto finish) {
    std::mt19937_64 rng(20261212u);
    for (size_t i = 0; i < n; ++i) write_one(next_value<T>(rng, i));
    finish();
    return 0;
}

#ifndef FASTIO_BLAZINGIO
template<typename T>
static bool read_scanf(T &x) {
    if constexpr (sizeof(T) == 4) return std::scanf("%" SCNd32, &x) == 1;
    else return std::scanf("%" SCNd64, &x) == 1;
}
template<typename T>
static void write_printf(T x) {
    if constexpr (sizeof(T) == 4) std::printf("%" PRId32 "\n", x);
    else std::printf("%" PRId64 "\n", x);
}
static void flush_stdio() {
    if (std::fflush(stdout) != 0) std::abort();
}
template<typename Reader, typename Writer, typename Flush>
static int self_test(Reader read, Writer write, Flush flush) {
    int32_t a, b, c, d;
    int64_t e, f;
    uint64_t g;
    if (!read(a) || !read(b) || !read(c) || !read(d) || !read(e) || !read(f) || !read(g) ||
        a != 0 || b != -1 || c != INT32_MIN || d != INT32_MAX ||
        e != INT64_MIN || f != INT64_MAX || g != UINT64_MAX) return 1;
    if (read(a)) return 2;
    write(int32_t{0}); write(b); write(c); write(d); write(e); write(f); write(g);
    flush(); flush();
    return 0;
}
#endif

template<typename T>
static int run(const std::string &mode, const std::string &backend, size_t n) {
#ifdef FASTIO_BLAZINGIO
    if (backend != "blazingio") return 2;
    if (mode == "in" || mode == "pipe")
        return run_input<T>(n, [](T &x) { std::cin >> x; return true; });
    if (mode == "out")
        return run_output<T>(n, [](T x) { std::cout << x << '\n'; }, [] { std::cout << std::flush; });
#else
    if (backend == "cin-fast") {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
    }
    if (mode == "in" || mode == "pipe") {
        if (backend == "mmap") {
            FasterIO::init();
            return run_input<T>(n, [](T &x) { return FasterIO::can_read(x); });
        }
        if (backend == "fastest") {
            FastestIO::init();
            return run_input<T>(n, [](T &x) { return FastestIO::can_read(x); });
        }
        if (backend == "fread") return run_input<T>(n, [](T &x) { return FastIO::can_read(x); });
        if (backend == "unlocked") return run_input<T>(n, [](T &x) { return IO::can_read(x); });
        if (backend == "locked") return run_input<T>(n, [](T &x) { return Temp::can_read(x); });
        if (backend == "stdio") return run_input<T>(n, read_scanf<T>);
        if (backend == "cin" || backend == "cin-fast")
            return run_input<T>(n, [](T &x) { return bool(std::cin >> x); });
    }
    if (mode == "out") {
        if (backend == "mmap") return run_output<T>(n, [](T x) { FasterIO::writeln(x); }, FasterIO::flush);
        if (backend == "fastest") return run_output<T>(n, [](T x) { FastestIO::writeln(x); }, FastestIO::flush);
        if (backend == "fread") return run_output<T>(n, [](T x) { FastIO::writeln(x); }, FastIO::flush);
        if (backend == "unlocked") return run_output<T>(n, [](T x) { IO::writeln(x); }, flush_stdio);
        if (backend == "locked") return run_output<T>(n, [](T x) { Temp::writeln(x); }, flush_stdio);
        if (backend == "stdio") return run_output<T>(n, write_printf<T>, flush_stdio);
        if (backend == "cin" || backend == "cin-fast")
            return run_output<T>(n, [](T x) { std::cout << x << '\n'; }, [] { std::cout.flush(); });
    }
#endif
    return 2;
}

int main(int argc, char **argv) {
#ifndef FASTIO_BLAZINGIO
    if (argc == 3 && std::strcmp(argv[1], "self-test") == 0) {
        const std::string backend = argv[2];
        if (backend == "mmap") {
            FasterIO::init();
            return self_test([](auto &x) { return FasterIO::can_read(x); },
                             [](auto x) { FasterIO::writeln(x); }, FasterIO::flush);
        }
        if (backend == "fastest") {
            FastestIO::init();
            return self_test([](auto &x) { return FastestIO::can_read(x); },
                             [](auto x) { FastestIO::writeln(x); }, FastestIO::flush);
        }
        if (backend == "fread")
            return self_test([](auto &x) { return FastIO::can_read(x); },
                             [](auto x) { FastIO::writeln(x); }, FastIO::flush);
        if (backend == "unlocked")
            return self_test([](auto &x) { return IO::can_read(x); },
                             [](auto x) { IO::writeln(x); }, flush_stdio);
        if (backend == "locked")
            return self_test([](auto &x) { return Temp::can_read(x); },
                             [](auto x) { Temp::writeln(x); }, flush_stdio);
        return 2;
    }
#endif
    if (argc != 5) {
        std::fprintf(stderr, "usage: %s in|pipe|out backend count int32|int64\n", argv[0]);
        return 2;
    }
    const std::string mode = argv[1], backend = argv[2], profile = argv[4];
    if (mode == "pipe") {
        struct stat st;
        if (fstat(STDIN_FILENO, &st) != 0 || !S_ISFIFO(st.st_mode)) {
            std::fprintf(stderr, "stdin must be a pipe\n");
            return 2;
        }
    }
    size_t n = 0;
    const char *last = argv[3] + std::strlen(argv[3]);
    auto parsed = std::from_chars(argv[3], last, n);
    if (parsed.ec != std::errc{} || parsed.ptr != last || n == 0) return 2;
    if (profile == "int32") return run<int32_t>(mode, backend, n);
    if (profile == "int64") return run<int64_t>(mode, backend, n);
    return 2;
}
FASTIO_BENCHMARK_CPP

"$CXX" -std=c++23 -Wall -Wextra "${flags[@]}" -I"$PWD" "$work/benchmark.cpp" -o "$work/test"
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
    "$CXX" -std=c++23 "${flags[@]}" -DFASTIO_BLAZINGIO -I"$work" -I"$PWD" "$work/benchmark.cpp" -o "$work/blazing"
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
