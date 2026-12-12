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
