// Single-threaded decimal integer I/O for programming contests (C++17+).
// Input must contain whitespace-separated, representable decimal integers.
// Select FastIO (buffered fread) or FasterIO (mmap with buffered fallback).
// Call init() before any input if using freopen; never mix input backends.
// Call flush() after output. No external dependencies.
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail {
inline constexpr std::size_t buffer_size = 1u << 20;
inline bool digit(int c) { return static_cast<unsigned>(c - '0') <= 9u; }
inline bool space(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

template<class T, class Next>
inline bool read_integer(T& out, Next next) {
    static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);
    using U = std::make_unsigned_t<T>;
    int c = next();
    while (space(c)) c = next();
    const bool negative = c == '-';
    if (negative || c == '+') c = next();
    if (!digit(c)) return false;
    // The input is trusted to be in range. Unsigned accumulation handles MIN.
    U value = 0;
    do {
        value = static_cast<U>(value * U{10} + static_cast<U>(c - '0'));
        c = next();
    } while (digit(c));
    if (c != EOF && !space(c)) return false;
    if (negative) {
        if constexpr (std::is_signed_v<T>) {
            constexpr U min_magnitude = static_cast<U>(std::numeric_limits<T>::max()) + U{1};
            if (value > min_magnitude) return false;
            out = value == min_magnitude ? std::numeric_limits<T>::min()
                                          : static_cast<T>(-static_cast<T>(value));
        } else return false;
    } else {
        if constexpr (std::is_signed_v<T>)
            if (value > static_cast<U>(std::numeric_limits<T>::max())) return false;
        out = static_cast<T>(value);
    }
    return true;
}

class Input {
    char buffer_[buffer_size];
    const char* pos_ = buffer_;
    const char* end_ = buffer_;
    const bool prefer_mmap_;
    bool initialized_ = false;
    const char* mapping_ = nullptr;
    std::size_t mapping_size_ = 0;

    void release() {
#if defined(__unix__) || defined(__APPLE__)
        if (mapping_) ::munmap(const_cast<char*>(mapping_), mapping_size_);
#endif
        mapping_ = nullptr;
        mapping_size_ = 0;
        pos_ = end_ = buffer_;
    }
public:
    explicit Input(bool prefer_mmap) : prefer_mmap_(prefer_mmap) {}
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;
    ~Input() { release(); }

    void init() {
        release();
        initialized_ = true;
#if defined(__unix__) || defined(__APPLE__)
        if (prefer_mmap_) {
            const int fd = ::fileno(stdin);
            struct stat st {};
            if (fd >= 0 && ::fstat(fd, &st) == 0 && S_ISREG(st.st_mode) &&
                st.st_size > 0 && static_cast<std::uintmax_t>(st.st_size) <=
                    static_cast<std::uintmax_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                ::lseek(fd, 0, SEEK_CUR) == 0) {
                const auto size = static_cast<std::size_t>(st.st_size);
                void* p = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
                if (p != MAP_FAILED) {
                    mapping_ = static_cast<const char*>(p);
                    mapping_size_ = size;
                    pos_ = mapping_;
                    end_ = mapping_ + size;
                }
            }
        }
#endif
    }
    bool mapped() const { return mapping_ != nullptr; }
    inline int get_buffered() {
        if (pos_ == end_) {
            const auto n = std::fread(buffer_, 1, buffer_size, stdin);
            pos_ = buffer_;
            end_ = buffer_ + n;
            if (n == 0) return EOF;
        }
        return static_cast<unsigned char>(*pos_++);
    }
    inline int get() {
        if (!initialized_) init();
        if (mapping_) return pos_ == end_ ? EOF : static_cast<unsigned char>(*pos_++);
        return get_buffered();
    }
    template<class T> inline bool read(T& t) {
        if (!initialized_) init();
        if (mapping_) {
            const char* pos = pos_;
            const char* const end = end_;
            const bool ok = read_integer(t, [&] {
                return pos == end ? EOF : static_cast<unsigned char>(*pos++);
            });
            pos_ = pos;
            return ok;
        }
        return read_integer(t, [this] { return get_buffered(); });
    }
};

class Output {
    char buffer_[buffer_size];
    char* pos_ = buffer_;
    const bool unlocked_;
    void drain() {
        const auto n = static_cast<std::size_t>(pos_ - buffer_);
        if (n == 0) return;
#if defined(__linux__)
        const auto written = unlocked_ ? ::fwrite_unlocked(buffer_, 1, n, stdout)
                                       : std::fwrite(buffer_, 1, n, stdout);
#else
        const auto written = std::fwrite(buffer_, 1, n, stdout);
#endif
        if (written != n) std::abort();
        pos_ = buffer_;
    }
public:
    explicit Output(bool unlocked) : unlocked_(unlocked) {}
    inline void put(char c) {
        if (pos_ == buffer_ + buffer_size) drain();
        *pos_++ = c;
    }
    template<class T> inline void write(T x) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);
        constexpr auto need = std::numeric_limits<T>::digits10 + 3;
        if (buffer_ + buffer_size - pos_ < need) drain();
        const auto result = std::to_chars(pos_, buffer_ + buffer_size, x);
        if (result.ec != std::errc{}) std::abort();
        pos_ = result.ptr;
    }
    void flush() {
        drain();
        if (std::fflush(stdout) != 0) std::abort();
    }
};
} // namespace fast_io_detail

// Original getchar_unlocked / putchar_unlocked backend.
namespace IO {
inline int getchar() {
#if defined(__linux__) || defined(__APPLE__)
    return ::getchar_unlocked();
#else
    return std::getchar();
#endif
}
inline void putchar(char c) {
#if defined(__linux__) || defined(__APPLE__)
    ::putchar_unlocked(static_cast<unsigned char>(c));
#else
    std::putchar(static_cast<unsigned char>(c));
#endif
}
template<class T, class... Args> inline bool can_read(T& t, Args&... args) {
    if (!fast_io_detail::read_integer(t, [] { return IO::getchar(); })) return false;
    if constexpr (sizeof...(args)) return can_read(args...);
    return true;
}
template<class T, class... Args> inline bool read(T& t, Args&... args) { return can_read(t, args...); }
template<class T> inline void write(T x) {
    char buf[std::numeric_limits<T>::digits10 + 3];
    const auto r = std::to_chars(buf, buf + sizeof(buf), x);
    for (const char* p = buf; p != r.ptr; ++p) IO::putchar(*p);
}
template<class T, class... Args> inline void writeln(T x, Args... args) {
    write(x); putchar('\n');
    if constexpr (sizeof...(args)) writeln(args...);
}
inline void flush() { if (std::fflush(stdout) != 0) std::abort(); }
} // namespace IO

namespace FastIO {
inline fast_io_detail::Input input{false};
inline fast_io_detail::Output output{false};
inline void init() { input.init(); }
inline int getchar() { return input.get(); }
inline void putchar(char c) { output.put(c); }
template<class T, class... Args> inline bool read(T& t, Args&... args) {
    if (!input.read(t)) return false;
    if constexpr (sizeof...(args)) return read(args...);
    return true;
}
template<class T, class... Args> inline bool can_read(T& t, Args&... args) { return read(t, args...); }
template<class T> inline void write(T x) { output.write(x); }
template<class T, class... Args> inline void writeln(T x, Args... args) {
    write(x); putchar('\n');
    if constexpr (sizeof...(args)) writeln(args...);
}
inline void flush() { output.flush(); }
} // namespace FastIO

namespace FasterIO {
inline fast_io_detail::Input input{true};
inline fast_io_detail::Output output{true};
inline void init() { input.init(); }
inline int getchar() { return input.get(); }
inline void putchar(char c) { output.put(c); }
template<class T, class... Args> inline bool read(T& t, Args&... args) {
    if (!input.read(t)) return false;
    if constexpr (sizeof...(args)) return read(args...);
    return true;
}
template<class T, class... Args> inline bool can_read(T& t, Args&... args) { return read(t, args...); }
template<class T> inline void write(T x) { output.write(x); }
template<class T, class... Args> inline void writeln(T x, Args... args) {
    write(x); putchar('\n');
    if constexpr (sizeof...(args)) writeln(args...);
}
inline void flush() { output.flush(); }
} // namespace FasterIO
