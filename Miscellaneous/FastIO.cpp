/**
 * Optimized integer, double and string input/output for Linux.
 * It has been tested in Linux csx.cs.ucalgary.ca (g++ -std=c++17 -Wall -O2).
 * Make sure to run the test before using it.
 */

// Performance depends on the input source and workload.
// See FastIOTest.sh for benchmarks.

/**
 * Independent integer I/O namespaces: IO/FastIO/FasterIO.
 * DoubleIO and StringIO handle double and string input/output.
 * Input integers must be in range.
 */

#include <bits/extc++.h>
#include <charconv>
#include <bit>
#include <climits>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
#include <cerrno>

// Linux memory mapping and POSIX I/O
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

namespace FastIO {

    static constexpr int MAXSIZE = 1024 * 1024;
    static char input_buffer[MAXSIZE];
    static const char *ptr1 = input_buffer;
    static const char *ptr2 = input_buffer;
    static bool initialized = false;
    static bool mapped = false;
    static char output_buffer[MAXSIZE];
    static char *ptr = output_buffer;

    inline static
    void init() {
        if (initialized) return;
        initialized = true;

        struct stat sb;
        if (fstat(STDIN_FILENO, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size <= 0 || static_cast<uintmax_t>(sb.st_size) >=
                static_cast<uintmax_t>(PTRDIFF_MAX) ||
            lseek(STDIN_FILENO, 0, SEEK_CUR) != 0) return;

        const size_t size = static_cast<size_t>(sb.st_size);
        void *mapping = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, STDIN_FILENO, 0);
        if (mapping == MAP_FAILED) return;
        ptr1 = static_cast<const char *>(mapping);
        ptr2 = ptr1 + size;
        mapped = true;
    }

    inline static
    bool fetch() {
        if (!initialized) init();
        if (ptr1 != ptr2) return true;
        if (mapped) return false;

        ssize_t n;
        do {
            n = ::read(STDIN_FILENO, input_buffer, MAXSIZE);
        } while (n < 0 && errno == EINTR);
        if (n < 0) std::abort();
        ptr1 = input_buffer;
        ptr2 = input_buffer + n;
        return n != 0;
    }

    inline static
    int getchar() {
        if (ptr1 == ptr2 && !fetch()) return EOF;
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

    // Execute this function after using write() on all numbers for output.
    inline
    void flush() {
        char *p = output_buffer;
        while (p != ptr) {
            ssize_t n = ::write(STDOUT_FILENO, p, ptr - p);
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

    template<typename T>
    inline void write(T x) {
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
}

// Usage: FasterIO::init(); ...; FasterIO::flush();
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
namespace FasterIO {

    static constexpr size_t INPUT_SIZE = 64 * 1024;
    static constexpr size_t MAXSIZE = 1024 * 1024;
    static constexpr unsigned DECIMAL_BASE = 10;
    static constexpr unsigned DIGIT_MASK = 0x0f;
    static constexpr unsigned char SENTINEL = '\n';

    static unsigned char input_buffer[INPUT_SIZE + 1];
    static unsigned char *input_ptr = input_buffer;
    static unsigned char *input_end = input_buffer;
    static unsigned char *mapped_buffer = nullptr;
    static size_t total_size = 0;
    static bool eof = false;

    static char output_buffer[MAXSIZE];
    static char *output_ptr = output_buffer;

    inline static
    void init() {
        if (mapped_buffer) munmap(mapped_buffer, total_size + 1);
        mapped_buffer = nullptr;
        total_size = 0;
        input_ptr = input_end = input_buffer;
        eof = false;

        struct stat sb;
        if (fstat(STDIN_FILENO, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size <= 0 || static_cast<uintmax_t>(sb.st_size) >=
                static_cast<uintmax_t>(PTRDIFF_MAX) ||
            lseek(STDIN_FILENO, 0, SEEK_CUR) != 0) return;

        const size_t size = static_cast<size_t>(sb.st_size);
        const long page_size = sysconf(_SC_PAGESIZE);
        if (page_size <= 0) return;

        void *mapping = mmap(nullptr, size + 1, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE, STDIN_FILENO, 0);
        if (mapping == MAP_FAILED) return;
        auto *base = static_cast<unsigned char *>(mapping);

        // A page-aligned EOF requires an anonymous page for the sentinel.
        if (size % static_cast<size_t>(page_size) == 0 &&
            mmap(base + size, 1, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) {
            munmap(base, size + 1);
            return;
        }

        mapped_buffer = base;
        total_size = size;
        input_ptr = base;
        input_end = base + size;
        *input_end = SENTINEL;
    }

    inline static
    bool fetch() {
        if (input_ptr != input_end) return true;
        if (mapped_buffer || eof) return false;

        ssize_t n;
        do {
            n = ::read(STDIN_FILENO, input_buffer, INPUT_SIZE);
        } while (n < 0 && errno == EINTR);
        if (n < 0) std::abort();

        input_ptr = input_buffer;
        input_end = input_buffer + n;
        *input_end = SENTINEL;
        eof = n == 0;
        return !eof;
    }

    inline static
    int getchar() {
        return fetch() ? *input_ptr++ : EOF;
    }

    inline static
    bool is_digit(unsigned c) {
        return (c ^ '0') < DECIMAL_BASE;
    }

    template<typename T>
    inline
    bool can_read(T &t) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                      sizeof(T) <= sizeof(uint64_t));

        // Input must contain whitespace-separated, representable integers.
        do {
            if (!fetch()) return false;
            while (input_ptr != input_end && *input_ptr <= ' ') ++input_ptr;
        } while (input_ptr == input_end);

        const bool negative = *input_ptr == '-';
        if (negative || *input_ptr == '+') {
            ++input_ptr;
            if (!fetch()) return false;
        }

        unsigned c = *input_ptr;
        if (!is_digit(c)) return false;
        std::make_unsigned_t<T> value = 0;

        // The sentinel ends each digit scan without a per-byte bounds check.
        // A token may continue in the next chunk.
        do {
            auto *p = input_ptr;
            do {
                value = static_cast<std::make_unsigned_t<T>>(
                    value * DECIMAL_BASE + (c & DIGIT_MASK));
            } while (is_digit(c = *++p));
            input_ptr = p;
        } while (input_ptr == input_end && fetch() && is_digit(c = *input_ptr));

        if (input_ptr != input_end) {
            if (*input_ptr > ' ') return false;
            ++input_ptr;
        }

        if constexpr (std::is_signed_v<T>) {
            constexpr auto min_magnitude = static_cast<std::make_unsigned_t<T>>(
                std::numeric_limits<T>::max()) + std::make_unsigned_t<T>{1};
            if (negative && value == min_magnitude)
                t = std::numeric_limits<T>::min();
            else
                t = negative ? -static_cast<T>(value) : static_cast<T>(value);
        } else {
            t = negative ? static_cast<T>(-value) : static_cast<T>(value);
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
        while (p != output_ptr) {
            const ssize_t n = ::write(STDOUT_FILENO, p,
                                      static_cast<size_t>(output_ptr - p));
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) std::abort();
            p += n;
        }
        output_ptr = output_buffer;
    }

    inline static
    void putchar(const char &ch) {
        if (output_ptr == output_buffer + MAXSIZE) flush();
        *output_ptr++ = ch;
    }

    // Decimal pairs and the maximum number of digits of each unsigned type.
    static constexpr int DIGITS_PER_PAIR = 2;
    static constexpr unsigned PAIR_BASE = DECIMAL_BASE * DECIMAL_BASE;
    static constexpr int UINT32_DIGITS = std::numeric_limits<uint32_t>::digits10 + 1;
    static constexpr int UINT64_DIGITS = std::numeric_limits<uint64_t>::digits10 + 1;
    static constexpr int OUTPUT_RESERVE = UINT64_DIGITS + 1; // optional sign
    static constexpr int WORD_BITS = std::numeric_limits<uint64_t>::digits;

    static constexpr auto decimal_lut = [] {
        std::array<std::array<char, DIGITS_PER_PAIR>, PAIR_BASE> table{};
        for (unsigned i = 0; i < PAIR_BASE; ++i) {
            table[i] = {static_cast<char>('0' + i / DECIMAL_BASE),
                        static_cast<char>('0' + i % DECIMAL_BASE)};
        }
        return table;
    }();

    static constexpr auto powers_of_ten = [] {
        std::array<uint64_t, UINT64_DIGITS> table{};
        table[0] = 1;
        for (size_t i = 1; i < table.size(); ++i)
            table[i] = table[i - 1] * DECIMAL_BASE;
        return table;
    }();

    inline static
    int decimal_digits(uint64_t value) {
        if (value == 0) return 1;

        // 1233 / 2^12 approximates log10(2); correct against the exact power.
        constexpr int LOG10_2_NUMERATOR = 1233;
        constexpr int LOG10_2_SHIFT = 12;
        const int bit_length = WORD_BITS - __builtin_clzll(value);
        const int estimate = (bit_length * LOG10_2_NUMERATOR) >> LOG10_2_SHIFT;
        return estimate + 1 - (value < powers_of_ten[estimate]);
    }

    inline static
    void write_uint32(uint32_t value) {
        // 7 integer bits hold a decimal pair; the remaining 57 are fractional.
        // ceil(2^57 / 10^8) is the fixed-point reciprocal used by BlazingIO.
        constexpr int PAIR_BITS = 7;
        constexpr int FRACTION_BITS = WORD_BITS - PAIR_BITS;
        constexpr uint64_t DECIMAL_SCALE = powers_of_ten[UINT32_DIGITS - DIGITS_PER_PAIR];
        constexpr uint64_t RECIPROCAL = ((uint64_t{1} << FRACTION_BITS) +
                                         DECIMAL_SCALE - 1) / DECIMAL_SCALE;
        // 100 = 25 * 2^2; absorb the power of two into the shift and mask.
        constexpr int PAIR_SHIFT = 2;
        constexpr unsigned PAIR_MULTIPLIER = PAIR_BASE >> PAIR_SHIFT;

        char buf[UINT32_DIGITS];
        uint64_t n = RECIPROCAL * value;
        int shift = FRACTION_BITS;
        uint64_t mask = (uint64_t{1} << FRACTION_BITS) - 1;
        for (int i = 0; i < UINT32_DIGITS; i += DIGITS_PER_PAIR) {
            memcpy(buf + i, decimal_lut[n >> shift].data(), DIGITS_PER_PAIR);
            n = (n & mask) * PAIR_MULTIPLIER;
            shift -= PAIR_SHIFT;
            mask >>= PAIR_SHIFT;
        }

        const int digits = decimal_digits(value);
        memcpy(output_ptr, buf + UINT32_DIGITS - digits, digits);
        output_ptr += digits;
    }

#if defined(__SIZEOF_INT128__)
    inline static
    uint64_t umul128(uint64_t a, uint64_t b, uint64_t &high) {
        const __uint128_t product = static_cast<__uint128_t>(a) * b;
        high = static_cast<uint64_t>(product >> WORD_BITS);
        return static_cast<uint64_t>(product);
    }

    inline static
    void write_uint64(uint64_t value) {
        // ceil(2^128 / 10^18), split into its high and low 64-bit words.
        constexpr uint64_t RECIPROCAL_HIGH = 18;
        constexpr uint64_t RECIPROCAL_LOW = 0x725dd1d243aba0e8ULL;

        char buf[UINT64_DIGITS];
        uint64_t high, tmp;
        uint64_t low = umul128(RECIPROCAL_HIGH, value, high);
        umul128(RECIPROCAL_LOW, value, tmp);
        high += __builtin_add_overflow(low, tmp + 1, &low);
        for (int i = 0; i < UINT64_DIGITS; i += DIGITS_PER_PAIR) {
            memcpy(buf + i, decimal_lut[high].data(), DIGITS_PER_PAIR);
            low = umul128(PAIR_BASE, low, high);
        }

        const int digits = decimal_digits(value);
        memcpy(output_ptr, buf + UINT64_DIGITS - digits, digits);
        output_ptr += digits;
    }
#endif

    template<typename T>
    inline void write(T x) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                      sizeof(T) <= sizeof(uint64_t));
        if (output_buffer + MAXSIZE - output_ptr < OUTPUT_RESERVE) flush();

        std::make_unsigned_t<T> value = static_cast<std::make_unsigned_t<T>>(x);
        if constexpr (std::is_signed_v<T>) {
            if (x < 0) {
                *output_ptr++ = '-';
                value = static_cast<std::make_unsigned_t<T>>(-value);
            }
        }

        if constexpr (sizeof(T) == sizeof(uint32_t)) {
            write_uint32(value);
#if defined(__SIZEOF_INT128__)
        } else if constexpr (sizeof(T) == sizeof(uint64_t)) {
            write_uint64(value);
#endif
        } else {
            const auto result = std::to_chars(output_ptr, output_buffer + MAXSIZE, value);
            if (result.ec != std::errc{}) std::abort();
            output_ptr = result.ptr;
        }
    }

    template<typename T>
    inline void writeln(T x) {
        write(x);
        putchar('\n');
    }
}


// Usage: DoubleIO::read(x); DoubleIO::writeln(x, 9); DoubleIO::flush();
namespace DoubleIO {

    static constexpr size_t MAXSIZE = 1024 * 1024;
    static char input_buffer[MAXSIZE];
    static char *input_ptr = input_buffer;
    static char *input_end = input_buffer;
    static char output_buffer[MAXSIZE];
    static char *output_ptr = output_buffer;

    inline static
    bool fetch() {
        if (input_ptr != input_end) return true;
        ssize_t n;
        do {
            n = ::read(STDIN_FILENO, input_buffer, MAXSIZE);
        } while (n < 0 && errno == EINTR);
        if (n < 0) std::abort();
        input_ptr = input_buffer;
        input_end = input_buffer + n;
        return input_ptr != input_end;
    }

    inline static
    bool parse(const char *first, const char *last, double &x) {
        if (first == last) return false;
        // from_chars does not accept a leading plus sign.
        if (*first == '+') {
            ++first;
            if (first == last || *first == '+' || *first == '-') return false;
        }
        const auto result = std::from_chars(first, last, x);
        return result.ec == std::errc{} && result.ptr == last;
    }

    inline
    bool can_read(double &x) {
        do {
            if (!fetch()) return false;
            while (input_ptr != input_end && *input_ptr <= ' ') ++input_ptr;
        } while (input_ptr == input_end);

        const char *first = input_ptr;
        while (input_ptr != input_end && *input_ptr > ' ') ++input_ptr;
        if (input_ptr != input_end) return parse(first, input_ptr, x);

        // Only tokens crossing a buffer boundary need a temporary string.
        std::string token(first, static_cast<size_t>(input_ptr - first));
        while (fetch()) {
            first = input_ptr;
            while (input_ptr != input_end && *input_ptr > ' ') ++input_ptr;
            token.append(first, static_cast<size_t>(input_ptr - first));
            if (input_ptr != input_end) break;
        }
        return parse(token.data(), token.data() + token.size(), x);
    }

    inline
    void read(double &x) {
        if (!can_read(x)) std::abort();
    }

    template<typename... Args>
    inline
    void read(double &x, Args &... args) {
        read(x);
        read(args...);
    }

    inline
    void flush() {
        char *p = output_buffer;
        while (p != output_ptr) {
            ssize_t n = ::write(STDOUT_FILENO, p, output_ptr - p);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) std::abort();
            p += n;
        }
        output_ptr = output_buffer;
    }

    inline static
    void putchar(char ch) {
        if (output_ptr == output_buffer + MAXSIZE) flush();
        *output_ptr++ = ch;
    }

    // Negative one selects shortest round-trip output; otherwise use fixed precision.
    inline
    void write(double x, int precision = -1) {
        if (precision < -1 || (precision >= 0 &&
            static_cast<size_t>(precision) >= MAXSIZE)) std::abort();

        const auto convert = [&] {
            if (precision == -1)
                return std::to_chars(output_ptr, output_buffer + MAXSIZE, x);
            return std::to_chars(output_ptr, output_buffer + MAXSIZE, x,
                                 std::chars_format::fixed, precision);
        };
        auto result = convert();
        if (result.ec == std::errc::value_too_large) {
            flush();
            result = convert();
        }
        if (result.ec != std::errc{}) std::abort();
        output_ptr = result.ptr;
    }

    inline
    void writeln(double x, int precision = -1) {
        write(x, precision);
        putchar('\n');
    }
}

// ASCII token I/O; input and output buffers are independent of other namespaces.
namespace StringIO {

    static constexpr size_t MAXSIZE = 1024 * 1024;
    static char input_buffer[MAXSIZE];
    static const char *input_ptr = input_buffer;
    static const char *input_end = input_buffer;
    static bool initialized = false;
    static bool mapped = false;
    static bool eof = false;
    static char output_buffer[MAXSIZE];
    static char *output_ptr = output_buffer;

    inline static
    void init() {
        if (initialized) return;
        initialized = true;
        struct stat sb;
        if (fstat(STDIN_FILENO, &sb) != 0 || !S_ISREG(sb.st_mode) ||
            sb.st_size <= 0 || static_cast<uintmax_t>(sb.st_size) >=
                static_cast<uintmax_t>(PTRDIFF_MAX) ||
            lseek(STDIN_FILENO, 0, SEEK_CUR) != 0) return;
        const size_t size = static_cast<size_t>(sb.st_size);
        void *mapping = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, STDIN_FILENO, 0);
        if (mapping == MAP_FAILED) return;
        input_ptr = static_cast<const char *>(mapping);
        input_end = input_ptr + size;
        mapped = true;
    }

    inline static
    bool fetch() {
        if (!initialized) init();
        if (input_ptr != input_end) return true;
        if (mapped || eof) return false;
        ssize_t n;
        do {
            n = ::read(STDIN_FILENO, input_buffer, MAXSIZE);
        } while (n < 0 && errno == EINTR);
        if (n < 0) std::abort();
        input_ptr = input_buffer;
        input_end = input_buffer + n;
        eof = n == 0;
        return !eof;
    }

    inline static
    bool is_space(char ch) {
        return static_cast<unsigned char>(ch) <= ' ';
    }

    // Find the first byte <= ASCII space, without reading beyond last.
    // SIMD and SWAR delimiter scans follow the BlazingIO approach (MIT above).
    inline static
    const char *scan(const char *first, const char *last) {
#if defined(__SSE2__)
        constexpr int SIMD_BYTES = 16;
        const __m128i space = _mm_set1_epi8(' ');
        while (last - first >= SIMD_BYTES) {
            __m128i x;
            memcpy(&x, first, SIMD_BYTES);
            const unsigned mask = _mm_movemask_epi8(_mm_cmpeq_epi8(_mm_max_epu8(x, space), space));
            if (mask) return first + __builtin_ctz(mask);
            first += SIMD_BYTES;
        }
#endif
        if constexpr (std::endian::native == std::endian::little) {
            constexpr uint64_t ONE_BYTES = 0x0101010101010101ULL;
            constexpr uint64_t HIGH_BITS = ONE_BYTES << 7;
            while (last - first >= static_cast<ptrdiff_t>(sizeof(uint64_t))) {
                uint64_t x;
                memcpy(&x, first, sizeof(x));
                const uint64_t mask = (x - ONE_BYTES * (' ' + 1)) & ~x & HIGH_BITS;
                if (mask) return first + __builtin_ctzll(mask) / CHAR_BIT;
                first += sizeof(x);
            }
        }
        while (first != last && !is_space(*first)) ++first;
        return first;
    }

    inline
    bool can_read(std::string &s) {
        do {
            if (!fetch()) return false;
            while (input_ptr != input_end && is_space(*input_ptr)) ++input_ptr;
        } while (input_ptr == input_end);

        const char *first = input_ptr;
        input_ptr = scan(first, input_end);
        s.assign(first, input_ptr);
        while (input_ptr == input_end && fetch()) {
            first = input_ptr;
            input_ptr = scan(first, input_end);
            s.append(first, input_ptr);
        }
        return true;
    }

    inline
    void read(std::string &s) {
        if (!can_read(s)) std::abort();
    }

    template<typename... Args>
    inline
    void read(std::string &s, Args &... args) {
        read(s);
        read(args...);
    }

    // Like std::getline: consume LF, retain CR and any other bytes.
    inline
    bool getline(std::string &s) {
        if (!fetch()) return false;
        s.clear();
        do {
            const char *newline = static_cast<const char *>(memchr(input_ptr, '\n', input_end - input_ptr));
            if (newline) {
                s.append(input_ptr, newline);
                input_ptr = newline + 1;
                return true;
            }
            s.append(input_ptr, input_end);
            input_ptr = input_end;
        } while (fetch());
        return true;
    }

    inline
    void flush() {
        char *p = output_buffer;
        while (p != output_ptr) {
            ssize_t n = ::write(STDOUT_FILENO, p, output_ptr - p);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) std::abort();
            p += n;
        }
        output_ptr = output_buffer;
    }

    inline
    void write(std::string_view s) {
        while (!s.empty()) {
            if (output_ptr == output_buffer + MAXSIZE) flush();
            const size_t n = std::min(s.size(), static_cast<size_t>(output_buffer + MAXSIZE - output_ptr));
            memcpy(output_ptr, s.data(), n);
            output_ptr += n;
            s.remove_prefix(n);
        }
    }

    inline
    void writeln(std::string_view s) {
        write(s);
        if (output_ptr == output_buffer + MAXSIZE) flush();
        *output_ptr++ = '\n';
    }
}

#ifdef FASTIO_BENCHMARK

template<typename T, typename Reader>
int benchmark(size_t count, Reader read) {
    uint64_t checksum = 0;
    for (size_t i = 0; i < count; ++i) {
        T x;
        if (!read(x)) return 1;
        checksum += static_cast<uint64_t>(x);
    }
    std::cout << checksum << '\n';
    return 0;
}

template<typename T>
int run_benchmark(const std::string &name, size_t count) {
    if (name == "generate") {
        std::mt19937_64 rng(42);
        std::uniform_int_distribution<T> dist(
            std::numeric_limits<T>::min(), std::numeric_limits<T>::max());
        std::ios::sync_with_stdio(false);
        uint64_t checksum = 0;
        for (size_t i = 0; i < count; ++i) {
            T x = i == 0 ? std::numeric_limits<T>::min() :
                  i == 1 ? std::numeric_limits<T>::max() : dist(rng);
            std::cout << x << '\n';
            checksum += static_cast<uint64_t>(x);
        }
        std::cerr << checksum << '\n';
        return 0;
    }

    if (name == "IO") return benchmark<T>(count, [](T &x) { return IO::can_read(x); });
    if (name == "FastIO") return benchmark<T>(count, [](T &x) { return FastIO::can_read(x); });
    if (name == "FasterIO") {
        FasterIO::init();
        return benchmark<T>(count, [](T &x) { return FasterIO::can_read(x); });
    }
    return 2;
}

static constexpr int DOUBLE_PRECISION = 9;

static double double_value(std::mt19937_64 &rng, size_t i, bool scientific) {
    if (i == 0) return 0.0;
    if (i == 1) return -0.0;
    if (scientific && i == 2) return std::numeric_limits<double>::max();
    if (scientific && i == 3) return std::numeric_limits<double>::min();
    if (scientific && i == 4) return std::numeric_limits<double>::denorm_min();
    std::uniform_int_distribution<int32_t> mantissa(-1000000000, 1000000000);
    double x = std::ldexp(static_cast<double>(mantissa(rng)), -10);
    if (scientific) {
        std::uniform_int_distribution<int> exponent(-1000, 990);
        x = std::ldexp(x, exponent(rng));
    }
    return x;
}

static uint64_t double_checksum(uint64_t checksum, double x) {
    uint64_t bits;
    static_assert(sizeof(bits) == sizeof(x));
    memcpy(&bits, &x, sizeof(bits));
    return checksum * 0x9e3779b185ebca87ULL + bits;
}

static int benchmark_double(const std::string &name, size_t count, bool scientific) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (name == "generate") {
        std::mt19937_64 rng(42);
        uint64_t checksum = 0;
        if (scientific)
            std::cout << std::scientific << std::setprecision(std::numeric_limits<double>::max_digits10);
        else
            std::cout << std::fixed << std::setprecision(10); // exact for multiples of 2^-10
        for (size_t i = 0; i < count; ++i) {
            const double x = double_value(rng, i, scientific);
            std::cout << x << '\n';
            checksum = double_checksum(checksum, x);
        }
        std::cerr << checksum << '\n';
        return 0;
    }

    if (name == "DoubleIO" || name == "cin-fast") {
        uint64_t checksum = 0;
        const bool custom = name == "DoubleIO";
        for (size_t i = 0; i < count; ++i) {
            double x;
            if (custom ? !DoubleIO::can_read(x) : !(std::cin >> x)) return 1;
            checksum = double_checksum(checksum, x);
        }
        std::cout << checksum << '\n';
        return 0;
    }

    if (name == "DoubleIO-out" || name == "cout-fast") {
        std::mt19937_64 rng(42);
        const bool custom = name == "DoubleIO-out";
        if (!custom) std::cout << std::fixed << std::setprecision(DOUBLE_PRECISION);
        for (size_t i = 0; i < count; ++i) {
            const double x = double_value(rng, i, false);
            if (custom) DoubleIO::writeln(x, DOUBLE_PRECISION);
            else std::cout << x << '\n';
        }
        if (custom) DoubleIO::flush();
        else std::cout.flush();
        return 0;
    }
    return 2;
}

static uint64_t string_checksum(uint64_t checksum, std::string_view s) {
    return checksum * 0x9e3779b185ebca87ULL + s.size() +
        (s.empty() ? 0 : static_cast<unsigned char>(s.front()) + static_cast<unsigned char>(s.back()));
}

static int benchmark_string(const std::string &name, size_t count, const std::string &type) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    const bool line = type == "string-line";
    const bool short_token = type == "string-short";
    if (name == "generate" || name == "StringIO-out" || name == "cout-fast") {
        std::mt19937 rng(42);
        std::string pool(1024, 'a');
        for (char &ch : pool) ch = line && rng() % 5 == 0 ? ' ' : 'a' + rng() % 26;
        uint64_t checksum = 0;
        for (size_t i = 0; i < count; ++i) {
            const size_t len = short_token ? 1 + rng() % 24 : line ? rng() % 513 : 64 + rng() % 385;
            const size_t offset = rng() % (pool.size() - len + 1);
            const std::string_view s(pool.data() + offset, len);
            if (name == "StringIO-out") StringIO::writeln(s);
            else std::cout << s << '\n';
            if (name == "generate") checksum = string_checksum(checksum, s);
        }
        if (name == "StringIO-out") StringIO::flush();
        else std::cout.flush();
        if (name == "generate") std::cerr << checksum << '\n';
        return 0;
    }

    if (name == "StringIO" || name == "cin-fast") {
        const bool custom = name == "StringIO";
        std::string s;
        uint64_t checksum = 0;
        for (size_t i = 0; i < count; ++i) {
            const bool ok = line ? (custom ? StringIO::getline(s) : bool(std::getline(std::cin, s))) :
                                   (custom ? StringIO::can_read(s) : bool(std::cin >> s));
            if (!ok) return 1;
            checksum = string_checksum(checksum, s);
        }
        std::cout << checksum << '\n';
        return 0;
    }
    return 2;
}

int main(int argc, char **argv) {
    if (argc != 4) return 2;
    const size_t count = std::stoull(argv[3]);
    const std::string type = argv[2];
    if (type == "int32") return run_benchmark<int32_t>(argv[1], count);
    if (type == "int64") return run_benchmark<int64_t>(argv[1], count);
    if (type == "double-fixed") return benchmark_double(argv[1], count, false);
    if (type == "double-scientific") return benchmark_double(argv[1], count, true);
    if (type == "string-short" || type == "string-long" || type == "string-line")
        return benchmark_string(argv[1], count, type);
    return 2;
}

#endif
