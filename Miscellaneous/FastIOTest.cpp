// Benchmark driver; compile separately with -DFASTIO_BLAZINGIO and an upstream
// blazingio.min.hpp on the include path to enable the independent baseline.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>
#include <charconv>
#include <cinttypes>
#include <cctype>
#ifdef FASTIO_BLAZINGIO
#include <blazingio.min.hpp>
#else
#include "FastIO.cpp"
#endif

using I = int32_t;
static I next_value(std::mt19937& rng, std::size_t i, bool small) {
    if (i < 5) {
        constexpr I edges[] = {0, 1, -1, INT32_MIN, INT32_MAX};
        return edges[i];
    }
    if (small) return static_cast<I>(rng() % 2001u) - 1000;
    return static_cast<I>(static_cast<int64_t>(rng()) + INT32_MIN);
}

static int run_input(std::size_t n, auto read_one) {
    uint64_t sum = 0;
    for (std::size_t i = 0; i < n; ++i) {
        I x = 0;
        if (!read_one(x)) { std::fprintf(stderr, "input failed at %zu\n", i); return 1; }
        sum += static_cast<uint64_t>(static_cast<int64_t>(x));
    }
    std::printf("%zu %" PRIu64 "\n", n, sum);
    return 0;
}

static int run_output(std::size_t n, bool small, auto write_one, auto finish) {
    std::mt19937 rng(20261212u);
    for (std::size_t i = 0; i < n; ++i) write_one(next_value(rng, i, small));
    finish();
    return 0;
}

#ifndef FASTIO_BLAZINGIO
static bool read_locked(I& x) {
    return fast_io_detail::read_integer(x, [] { return std::getchar(); });
}
static void write_locked(I x) {
    char buf[16];
    auto r = std::to_chars(buf, buf + sizeof(buf), x);
    for (auto p = buf; p != r.ptr; ++p) std::putchar(*p);
    std::putchar('\n');
}
static int self_test() {
    // Input fixture: 0 -1 INT_MIN INT_MAX LLONG_MIN LLONG_MAX UINT64_MAX
    int a, b, c, d;
    int64_t e, f;
    uint64_t g;
    if (!FasterIO::read(a, b, c, d, e, f, g) ||
        a != 0 || b != -1 || c != INT32_MIN || d != INT32_MAX ||
        e != INT64_MIN || f != INT64_MAX || g != UINT64_MAX) return 1;
    if (FasterIO::read(a)) return 2;
    FasterIO::writeln(0, -1, c, d, e, f, g);
    FasterIO::flush();
    FasterIO::flush();
    return 0;
}
#endif

int main(int argc, char** argv) {
#ifndef FASTIO_BLAZINGIO
    if (argc == 2 && std::strcmp(argv[1], "self-test") == 0) return self_test();
#endif
    if (argc != 5) {
        std::fprintf(stderr, "usage: %s in|out backend count wide|small\n", argv[0]);
        return 2;
    }
    const std::string mode = argv[1], backend = argv[2], profile = argv[4];
    std::size_t n = 0;
    const char* last = argv[3] + std::strlen(argv[3]);
    const auto parsed = std::from_chars(argv[3], last, n);
    if (parsed.ec != std::errc{} || parsed.ptr != last || n == 0 ||
        (profile != "wide" && profile != "small")) return 2;
    const bool small = profile == "small";
#ifdef FASTIO_BLAZINGIO
    if (backend != "blazingio") return 2;
    if (mode == "in") return run_input(n, [](I& x) { std::cin >> x; return true; });
    if (mode == "out") return run_output(n, small, [](I x) { std::cout << x << '\n'; },
                                         [] { std::cout << std::flush; });
#else
    if (backend == "cin-fast") {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
    }
    if (mode == "in") {
        if (backend == "mmap") { FasterIO::init(); return run_input(n, [](I& x) { return FasterIO::read(x); }); }
        if (backend == "fread") { FastIO::init(); return run_input(n, [](I& x) { return FastIO::read(x); }); }
        if (backend == "unlocked") return run_input(n, [](I& x) { return IO::read(x); });
        if (backend == "locked") return run_input(n, read_locked);
        if (backend == "stdio") return run_input(n, [](I& x) { return std::scanf("%" SCNd32, &x) == 1; });
        if (backend == "cin" || backend == "cin-fast") return run_input(n, [](I& x) { return bool(std::cin >> x); });
    }
    if (mode == "out") {
        if (backend == "mmap") return run_output(n, small, [](I x) { FasterIO::writeln(x); }, FasterIO::flush);
        if (backend == "fread") return run_output(n, small, [](I x) { FastIO::writeln(x); }, FastIO::flush);
        if (backend == "unlocked") return run_output(n, small, [](I x) { IO::writeln(x); }, IO::flush);
        if (backend == "locked") return run_output(n, small, write_locked, IO::flush);
        if (backend == "stdio") return run_output(n, small, [](I x) { std::printf("%" PRId32 "\n", x); }, IO::flush);
        if (backend == "cin" || backend == "cin-fast") return run_output(n, small, [](I x) { std::cout << x << '\n'; }, [] { std::cout.flush(); });
    }
#endif
    return 2;
}
