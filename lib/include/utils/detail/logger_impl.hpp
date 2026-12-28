#pragma once

// Implementation of utils/logger.hpp. Do not include this file directly.

#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/ostream.h>
#include <fmt/ranges.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string_view>
#include <type_traits>

enum class LogLevel : uint8_t { DEBUG, INFO, WARN, ERROR, FATAL };

namespace logger_detail {

// Short lines fit in here, so they need no heap allocation
using Buffer = fmt::basic_memory_buffer<char, 1024>;

inline std::atomic<LogLevel> g_level = LogLevel::DEBUG;

// Gives stdout a bigger buffer than the default 4 KB, except on a terminal
inline auto enlarge_stdout_buffer() -> bool {
    static char buffer[1 << 16];
    if (isatty(STDOUT_FILENO) != 0) { return false; }
    return std::setvbuf(stdout, buffer, _IOFBF, sizeof(buffer)) == 0;
}

inline const bool g_stdout_enlarged = enlarge_stdout_buffer();

template <typename T>
concept Streamable = requires(std::ostream & out, const T& value) {
    out << value;
};

template <typename T>
void append(Buffer& out, const T& value) {
    if constexpr (std::is_same_v<T, char>) {
        out.push_back(value);
    } else if constexpr (std::is_null_pointer_v<T>) {
        append(out, std::string_view("nullptr"));
    } else if constexpr (std::is_convertible_v<const T&, std::string_view>) {
        if constexpr (std::is_pointer_v<T>) {
            if (value == nullptr) { return append(out, nullptr); }
        }
        std::string_view text = value;
        out.append(text.data(), text.data() + text.size());
    } else if constexpr (std::is_pointer_v<T>) {
        fmt::format_to(fmt::appender(out), "{}",
                       reinterpret_cast<const void*>(value));
    } else if constexpr (fmt::is_formattable<T>::value) {
        fmt::format_to(fmt::appender(out), FMT_COMPILE("{}"), value);
    } else if constexpr (Streamable<T>) {
        fmt::format_to(fmt::appender(out), "{}", fmt::streamed(value));
    } else if constexpr (std::is_enum_v<T>) {
        append(out, +static_cast<std::underlying_type_t<T>>(value));
    } else {
        static_assert(Streamable<T>,
                      "Cannot print this type: give it an operator<<");
    }
}

template <typename... Args>
void append_joined(Buffer& out, const Args&... args) {
    [[maybe_unused]] bool first = true;
    [[maybe_unused]] auto append_next = [&](const auto& arg) {
        if (!first) { out.push_back(' '); }
        first = false;
        append(out, arg);
    };
    (append_next(args), ...);
}

inline void write_to(std::FILE* p_file, const Buffer& out) {
    std::fwrite(out.data(), 1, out.size(), p_file);
}

// Appends the local time as HH:MM:SS.mmm
inline void append_time(Buffer& out) {
    using std::chrono::milliseconds;
    auto now = std::chrono::duration_cast<milliseconds>(
                   std::chrono::system_clock::now().time_since_epoch())
                   .count();
    std::time_t second = now / 1000;

    // localtime_r is slow, so call it only when the second changes
    thread_local std::time_t cached_second = -1;
    thread_local std::tm cached_time{};
    if (second != cached_second) {
        localtime_r(&second, &cached_time);
        cached_second = second;
    }
    fmt::format_to(fmt::appender(out), FMT_COMPILE("{:02}:{:02}:{:02}.{:03}"),
                   cached_time.tm_hour, cached_time.tm_min, cached_time.tm_sec,
                   now % 1000);
}

struct LevelStyle {
    std::string_view name;
    std::string_view color;
};

constexpr auto level_style(LogLevel level) -> LevelStyle {
    switch (level) {
        case LogLevel::DEBUG: return {"DEBUG", "\033[36m"};  // cyan
        case LogLevel::INFO : return {"INFO ", "\033[32m"};  // green
        case LogLevel::WARN : return {"WARN ", "\033[33m"};  // yellow
        case LogLevel::ERROR: return {"ERROR", "\033[31m"};  // red
        case LogLevel::FATAL: return {"FATAL", "\033[35m"};  // magenta
    }
    return {"?????", ""};
}

// Colors only on a terminal, and not if the user sets NO_COLOR
inline auto use_color(bool to_stderr) -> bool {
    static const bool allowed = std::getenv("NO_COLOR") == nullptr;
    static const bool out_is_terminal = isatty(STDOUT_FILENO) != 0;
    static const bool err_is_terminal = isatty(STDERR_FILENO) != 0;
    return allowed && (to_stderr ? err_is_terminal : out_is_terminal);
}

// Prints one message with level and time, if the level is not hidden
template <typename... Args>
void log(LogLevel level, const Args&... args) {
    if (level < g_level.load(std::memory_order_relaxed)) { return; }

    bool to_stderr = level >= LogLevel::WARN;
    bool color = use_color(to_stderr);
    LevelStyle style = level_style(level);

    Buffer out;
    if (color) { append(out, style.color); }
    out.push_back('[');
    append(out, style.name);
    append(out, "] [");
    append_time(out);
    append(out, "] ");
    append_joined(out, args...);
    if (color) { append(out, "\033[0m"); }
    out.push_back('\n');

    // Earlier normal output should appear before the error
    if (to_stderr) { std::fflush(stdout); }
    write_to(to_stderr ? stderr : stdout, out);
}

}  // namespace logger_detail
