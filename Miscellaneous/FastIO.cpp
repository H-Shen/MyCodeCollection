/**
 * An implementation of optimization on reading an integer
 * from stdin and writing an integer to stdout.
 * It has been tested in Linux csx.cs.ucalgary.ca (g++ -std=c++17 -Wall -O2).
 * Make sure to run the test before using it.
 */

// Performance depends on the input source and workload.
// See FastIOTest.cpp and FastIOTest.sh for benchmarks.

//Notice: getchar_unlocked()/putchar_unlocked() is compiler and OS specific and
// Windows user can replace them with _getchar_nolock()/_putchar_nolock()
// These two pairs of macros are not thread-safe.

/**
 * All the code about reading and writing have been packed separately in
 * namespaces(IO/FastIO/FasterIO/FastestIO), independently usable.
 * Temp is a locked stdio benchmark baseline. Input integers must be in range.
 */

#include <bits/extc++.h>
#include <charconv>
#include <cerrno>

// For FasterIO, Linux/Unix specific
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace IO {
      // Read and return false if EOF is encountered, otherwise return true
    template<typename T>
    inline
    bool can_read(T &t) {
        int n = 0;
        int c = getchar_unlocked();
        while (!isdigit(c)) {
            if (c == EOF) return false;
            n |= c == '-';
            c = getchar_unlocked();
        }
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = 0;
        while (isdigit(c)) {
            value = static_cast<std::make_unsigned_t<T>>(value * 10 + c - '0');
            c = getchar_unlocked();
        }
        if constexpr (std::is_signed_v<T>) {
            if (n && value == static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1})
                t = std::numeric_limits<T>::min();
            else
                t = n ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = n ? static_cast<T>(std::make_unsigned_t<T>{0} - value) : static_cast<T>(value);
        }
        return true;
    }
    template<typename T, typename... Args>
    inline
    bool can_read(T& t, Args&... args) {
        return can_read(t) && can_read(args...);
    }

    template<typename T>
    inline
    void read(T &t) {
        if (!can_read(t)) std::abort();
    }

    template<typename T, typename... Args>
    inline
    void read(T &t, Args &... args) {
        read(t);
        read(args...);
    }

    template<typename T>
    inline void write(T x) {
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                value = static_cast<std::make_unsigned_t<T>>(std::make_unsigned_t<T>{0} - value);
                putchar_unlocked('-');
            }
        }
        if (value > 9) write(value / 10);
        putchar_unlocked(value % 10 + '0');
    }

    template<typename T>
    inline void writeln(T x) {
        write(x);
        putchar_unlocked('\n');
    }
    template<typename T, typename... Args>
    inline void writeln(T t, Args... args) {
        writeln(t); writeln(args...);
    }
}

// Use getchar()/putchar() instead
// For test only
namespace Temp {
    template<typename T>
    inline
    bool can_read(T &t) {
        int n = 0;
        int c = getchar();
        while (!isdigit(c)) {
            if (c == EOF) return false;
            n |= c == '-';
            c = getchar();
        }
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = 0;
        while (isdigit(c)) {
            value = static_cast<std::make_unsigned_t<T>>(value * 10 + c - '0');
            c = getchar();
        }
        if constexpr (std::is_signed_v<T>) {
            if (n && value == static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1})
                t = std::numeric_limits<T>::min();
            else
                t = n ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = n ? static_cast<T>(std::make_unsigned_t<T>{0} - value) : static_cast<T>(value);
        }
        return true;
    }

    template<typename T, typename... Args>
    inline
    bool can_read(T &t, Args &... args) {
        return can_read(t) && can_read(args...);
    }

    template<typename T>
    inline
    void read(T &t) {
        if (!can_read(t)) std::abort();
    }

    template<typename T, typename... Args>
    inline
    void read(T &t, Args &... args) {
        read(t);
        read(args...);
    }

    template<typename T>
    inline void write(T x) {
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                value = static_cast<std::make_unsigned_t<T>>(std::make_unsigned_t<T>{0} - value);
                putchar('-');
            }
        }
        if (value > 9) write(value / 10);
        putchar(value % 10 + '0');
    }

    template<typename T>
    inline void writeln(T x) {
        write(x);
        putchar('\n');
    }
}

namespace FastIO {

    static constexpr int MAXSIZE = 1024 * 1024;
    static char input_buffer[MAXSIZE];
    static char *ptr1 = input_buffer + MAXSIZE;
    static char *ptr2 = input_buffer + MAXSIZE;
    static char output_buffer[MAXSIZE];
    static char *ptr = output_buffer;

    inline static
    int getchar() {
        if (ptr1 == ptr2) {
            ptr1 = input_buffer;
            ptr2 = input_buffer + fread(input_buffer, 1, MAXSIZE, stdin);
            if (ptr1 == ptr2) {
                return EOF;
            }
        }
        return static_cast<unsigned char>(*ptr1++);
    }

    template<typename T>
    inline
    bool can_read(T &t) {
        int n = 0;
        int c = getchar();
        while (!isdigit(c)) {
            if (c == EOF) return false;
            n |= c == '-';
            c = getchar();
        }
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = 0;
        while (isdigit(c)) {
            value = static_cast<std::make_unsigned_t<T>>(value * 10 + c - '0');
            c = getchar();
        }
        if constexpr (std::is_signed_v<T>) {
            if (n && value == static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1})
                t = std::numeric_limits<T>::min();
            else
                t = n ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = n ? static_cast<T>(std::make_unsigned_t<T>{0} - value) : static_cast<T>(value);
        }
        return true;
    }

    template<typename T, typename... Args>
    inline
    bool can_read(T &t, Args &... args) {
        return can_read(t) && can_read(args...);
    }

    template<typename T>
    inline
    void read(T &t) {
        if (!can_read(t)) std::abort();
    }

    template<typename T, typename... Args>
    inline
    void read(T &t, Args &... args) {
        read(t);
        read(args...);
    }

    inline static
    void putchar(const char &ch) {
        if (ptr - output_buffer == MAXSIZE) {
            if (fwrite(output_buffer, 1, MAXSIZE, stdout) != MAXSIZE) std::abort();
            ptr = output_buffer;
        }
        *ptr++ = ch;
    }

    template<typename T>
    inline void write(T x) {
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                value = static_cast<std::make_unsigned_t<T>>(std::make_unsigned_t<T>{0} - value);
                putchar('-');
            }
        }
        if (value > 9) write(value / 10);
        putchar(value % 10 + '0');
    }

    template<typename T>
    inline static void writeln(T x) {
        write(x);
        putchar('\n');
    }

    // Execute this function after using write() on all numbers for output.
    inline
    void flush() {
        if (fwrite(output_buffer, 1, ptr - output_buffer, stdout) != static_cast<size_t>(ptr - output_buffer)) std::abort();
        ptr = output_buffer;
        if (fflush(stdout) != 0) std::abort();
    }
}

// Usage: FasterIO::init(); ...; FasterIO::flush();
// If freopen() is needed, call it before init(). Pipe input uses fread.
namespace FasterIO {

    static constexpr int MAXSIZE = 1024 * 1024;
    static char *input_buffer = nullptr;
    static char pipe_buffer[MAXSIZE];
    static char *ptr0 = pipe_buffer;
    static char *ptr1 = pipe_buffer;
    static char output_buffer[MAXSIZE];
    static char *ptr = output_buffer;
    static size_t total_size = 0;

    inline static
    void init() {
        if (input_buffer) munmap(input_buffer, total_size);
        input_buffer = nullptr;
        total_size = 0;
        ptr0 = ptr1 = pipe_buffer;

        struct stat sb;
        int fd = fileno(stdin);
        if (fd < 0 || fstat(fd, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size <= 0 || static_cast<uintmax_t>(sb.st_size) >
            static_cast<uintmax_t>(PTRDIFF_MAX) || lseek(fd, 0, SEEK_CUR) != 0) return;

        void *mapped = mmap(nullptr, static_cast<size_t>(sb.st_size),
                            PROT_READ, MAP_PRIVATE, fd, 0);
        if (mapped == MAP_FAILED) return;
        input_buffer = static_cast<char *>(mapped);
        total_size = static_cast<size_t>(sb.st_size);
        ptr0 = input_buffer;
        ptr1 = input_buffer + total_size;
    }

    inline static
    int getchar() {
        if (ptr0 == ptr1) {
            if (input_buffer) return EOF;
            ptr0 = pipe_buffer;
            ptr1 = pipe_buffer + fread(pipe_buffer, 1, MAXSIZE, stdin);
            if (ptr0 == ptr1) return EOF;
        }
        return static_cast<unsigned char>(*ptr0++);
    }

    template<typename T>
    inline static
    bool can_read(T &t) {
        int n = 0;
        int c = getchar();
        while (!isdigit(c)) {
            if (c == EOF) return false;
            n |= c == '-';
            c = getchar();
        }
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = 0;
        while (isdigit(c)) {
            value = static_cast<std::make_unsigned_t<T>>(value * 10 + c - '0');
            c = getchar();
        }
        if constexpr (std::is_signed_v<T>) {
            if (n && value == static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1})
                t = std::numeric_limits<T>::min();
            else
                t = n ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = n ? static_cast<T>(std::make_unsigned_t<T>{0} - value) : static_cast<T>(value);
        }
        return true;
    }

    template<typename T, typename... Args>
    inline
    bool can_read(T &t, Args &... args) {
        return can_read(t) && can_read(args...);
    }

    template<typename T>
    inline static
    void read(T &t) {
        if (!can_read(t)) std::abort();
    }

    template<typename T, typename... Args>
    inline
    void read(T &t, Args &... args) {
        read(t);
        read(args...);
    }

    inline static
    void putchar(const char &ch) {
        if (ptr - output_buffer == MAXSIZE) {
#ifdef __linux__
            if (fwrite_unlocked(output_buffer, 1, MAXSIZE, stdout) != MAXSIZE) std::abort();
#else
            if (fwrite(output_buffer, 1, MAXSIZE, stdout) != MAXSIZE) std::abort();
#endif
            ptr = output_buffer;
        }
        *ptr++ = ch;
    }

    template<typename T>
    inline void write(T x) {
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                value = static_cast<std::make_unsigned_t<T>>(std::make_unsigned_t<T>{0} - value);
                putchar('-');
            }
        }
        if (value > 9) write(value / 10);
        putchar(value % 10 + '0');
    }

    template<typename T>
    inline void writeln(T x) {
        write(x);
        putchar('\n');
    }

    inline
    void flush() {
#ifdef __linux__
        if (fwrite_unlocked(output_buffer, 1, ptr - output_buffer, stdout) != static_cast<size_t>(ptr - output_buffer)) std::abort();
#else
        if (fwrite(output_buffer, 1, ptr - output_buffer, stdout) != static_cast<size_t>(ptr - output_buffer)) std::abort();
#endif
        ptr = output_buffer;
        if (fflush(stdout) != 0) std::abort();
    }
}

// Usage: FastestIO::init(); ...; FastestIO::flush();
// BlazingIO integer-only adaptation: sentinel scanning, 64 KiB read() refill,
// and fixed-point decimal formatting. No cin/cout macros or external headers.
// Source: https://github.com/purplesyringa/blazingio/tree/643a8f0e84fc82a3eeb0f4b9d2025c9e9c6aac77
/*
MIT License

Copyright (c) 2024 Alisa Sireneva

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
namespace FastestIO {

    static constexpr int MAXSIZE = 1024 * 1024;
    static constexpr int INPUT_SIZE = 65536;
    static unsigned char input_buffer[INPUT_SIZE + 1];
    static unsigned char *ptr0 = input_buffer;
    static unsigned char *ptr1 = input_buffer;
    static unsigned char *mapped_buffer = nullptr;
    static size_t total_size = 0;
    static bool eof = false;
    static char output_buffer[MAXSIZE];
    static char *ptr = output_buffer;

    inline static
    void init() {
        if (mapped_buffer) munmap(mapped_buffer, total_size + 1);
        mapped_buffer = nullptr;
        total_size = 0;
        ptr0 = ptr1 = input_buffer;
        eof = false;

        struct stat sb;
        int fd = fileno(stdin);
        if (fd < 0 || fstat(fd, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size <= 0 || static_cast<uintmax_t>(sb.st_size) >=
            static_cast<uintmax_t>(PTRDIFF_MAX) || lseek(fd, 0, SEEK_CUR) != 0) return;
        const size_t size = static_cast<size_t>(sb.st_size);
        const long page_size = sysconf(_SC_PAGESIZE);
        if (page_size <= 0) return;
        void *mapping = mmap(nullptr, size + 1, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0);
        if (mapping == MAP_FAILED) return;
        auto *base = static_cast<unsigned char *>(mapping);
        // When EOF is page-aligned, the sentinel needs its own anonymous page.
        if (size % static_cast<size_t>(page_size) == 0 &&
            mmap(base + size, 1, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) {
            munmap(base, size + 1);
            return;
        }
        mapped_buffer = base;
        total_size = size;
        ptr0 = base;
        ptr1 = base + size;
        *ptr1 = '\n';
    }

    inline static
    bool fetch() {
        if (ptr0 != ptr1) return true;
        if (mapped_buffer || eof) return false;
        ssize_t n;
        do {
            n = ::read(STDIN_FILENO, input_buffer, INPUT_SIZE);
        } while (n < 0 && errno == EINTR);
        if (n < 0) std::abort();
        ptr0 = input_buffer;
        ptr1 = input_buffer + n;
        *ptr1 = '\n';
        eof = n == 0;
        return !eof;
    }

    inline static
    int getchar() {
        return fetch() ? *ptr0++ : EOF;
    }

    template<typename T>
    inline
    bool can_read(T &t) {
        // Input contract: whitespace-separated, representable decimal integers.
        do {
            if (!fetch()) return false;
            while (*ptr0 <= ' ' && ptr0 != ptr1) ++ptr0;
        } while (ptr0 == ptr1);

        const bool negative = *ptr0 == '-';
        if (negative || *ptr0 == '+') {
            ++ptr0;
            if (!fetch()) return false;
        }
        unsigned c = *ptr0;
        if ((c ^ '0') > 9) return false;
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = 0;
        // The sentinel makes the inner digit loop independent of the buffer end.
        do {
            auto *p = ptr0;
            do {
                value = static_cast<std::make_unsigned_t<T>>(value * 10 + (c & 15));
            } while (((c = *++p) ^ '0') <= 9);
            ptr0 = p;
        } while (ptr0 == ptr1 && fetch() && ((c = *ptr0) ^ '0') <= 9);

        if (ptr0 != ptr1) {
            if (*ptr0 > ' ') return false;
            ++ptr0;
        }
        if constexpr (std::is_signed_v<T>) {
            if (negative && value == static_cast<std::make_unsigned_t<T>>(std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1})
                t = std::numeric_limits<T>::min();
            else
                t = negative ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = negative ? static_cast<T>(std::make_unsigned_t<T>{0} - value) : static_cast<T>(value);
        }
        return true;
    }

    template<typename T, typename... Args>
    inline
    bool can_read(T &t, Args &... args) {
        return can_read(t) && can_read(args...);
    }

    template<typename T>
    inline
    void read(T &t) {
        if (!can_read(t)) std::abort();
    }

    template<typename T, typename... Args>
    inline
    void read(T &t, Args &... args) {
        read(t);
        read(args...);
    }

    inline
    void flush() {
        char *p = output_buffer;
        while (p != ptr) {
            ssize_t n = ::write(STDOUT_FILENO, p, static_cast<size_t>(ptr - p));
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) std::abort();
            p += n;
        }
        ptr = output_buffer;
    }

    inline static
    void putchar(const char &ch) {
        if (ptr - output_buffer == MAXSIZE) flush();
        *ptr++ = ch;
    }

    static constexpr auto decimal_lut = [] {
        std::array<std::array<char, 2>, 100> table{};
        for (int i = 0; i < 100; ++i)
            table[i] = {static_cast<char>('0' + i / 10), static_cast<char>('0' + i % 10)};
        return table;
    }();

    static constexpr auto powers_of_ten = [] {
        std::array<uint64_t, 20> table{};
        table[1] = 10;
        for (size_t i = 2; i < table.size(); ++i) table[i] = table[i - 1] * 10;
        return table;
    }();

    inline static
    int decimal_digits(uint64_t value) {
        const int t = ((64 - __builtin_clzll(value | 1)) * 1233) >> 12;
        return t + 1 - (value < powers_of_ten[t]);
    }

#if defined(__SIZEOF_INT128__)
    inline static
    uint64_t umul128(uint64_t a, uint64_t b, uint64_t &high) {
        __uint128_t product = static_cast<__uint128_t>(a) * b;
        high = static_cast<uint64_t>(product >> 64);
        return static_cast<uint64_t>(product);
    }
#endif

    template<typename T>
    inline void write(T x) {
        using std::make_unsigned_t<T> = std::make_unsigned_t<T>;
        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if (output_buffer + MAXSIZE - ptr < 24) flush();
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                *ptr++ = '-';
                value = static_cast<std::make_unsigned_t<T>>(std::make_unsigned_t<T>{0} - value);
            }
        }
        if constexpr (sizeof(T) == 4) {
            char buf[10];
            uint64_t n = 1441151881ULL * value;
            int shift = 57;
            uint64_t mask = ~0ULL >> 7;
            for (int i = 0; i < 5; ++i) {
                memcpy(buf + i * 2, decimal_lut[n >> shift].data(), 2);
                n = (n & mask) * 25;
                shift -= 2;
                mask >>= 2;
            }
            int digits = decimal_digits(value);
            memcpy(ptr, buf + 10 - digits, digits);
            ptr += digits;
#if defined(__SIZEOF_INT128__)
        } else if constexpr (sizeof(T) == 8) {
            char buf[20];
            uint64_t high, tmp;
            uint64_t low = umul128(18, value, high);
            umul128(0x725dd1d243aba0e8ULL, value, tmp);
            high += __builtin_add_overflow(low, tmp + 1, &low);
            for (int i = 0; i < 10; ++i) {
                memcpy(buf + i * 2, decimal_lut[high].data(), 2);
                low = umul128(100, low, high);
            }
            int digits = decimal_digits(value);
            memcpy(ptr, buf + 20 - digits, digits);
            ptr += digits;
#endif
        } else {
            auto result = std::to_chars(ptr, output_buffer + MAXSIZE, value);
            if (result.ec != std::errc{}) std::abort();
            ptr = result.ptr;
        }
    }

    template<typename T>
    inline void writeln(T x) {
        write(x);
        putchar('\n');
    }
}
