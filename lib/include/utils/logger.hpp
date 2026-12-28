#pragma once

#include "utils/detail/logger_impl.hpp"

// -----------------------------------------------------------------------------
// Printing and logging
// -----------------------------------------------------------------------------
// Usage:
//     print("Sorted:", arr);           // Sorted: [1, 2, 3]
//     print(fmt::join(arr, " "));      // 1 2 3
//     put(i, ' ');                     // no separator, no newline
//     printfmt("{:>5.2f}|\n", 3.14159);  // format string, no newline
//
//     info("size", 42);                // [INFO ] [12:30:05.123] size 42
//     set_level(LogLevel::WARN);       // hide debug() and info()
//                                  // levels: DEBUG INFO WARN ERROR FATAL
//
// print() and put() take everything fmt can format (numbers, strings,
// containers, pairs), and pointers, enums and types that have an operator<<.
// Unlike cout, they show all digits of a double (0.1 + 0.2 is
// 0.30000000000000004) and bools as true/false. For fixed digits use printfmt.
//
// Output goes through stdout, so it can be mixed with printf and cout (unless
// sync_with_stdio(false) is used). Each call writes its text in one piece, so
// lines from different threads never mix. A terminal shows every line at once;
// files and pipes are written in blocks. Call flush() to write immediately.
// warn(), error() and fatal() go to stderr.
// -----------------------------------------------------------------------------

// ------------------------------- Printing ------------------------------------

// Prints the arguments separated by spaces, then a newline
template <typename... Args>
void print(const Args&... args) {
    logger_detail::Buffer out;
    logger_detail::append_joined(out, args...);
    out.push_back('\n');
    logger_detail::write_to(stdout, out);
}

// Prints the arguments as they are: no separator, no newline
template <typename... Args>
void put(const Args&... args) {
    logger_detail::Buffer out;
    (logger_detail::append(out, args), ...);
    logger_detail::write_to(stdout, out);
}

// Prints with a format string that is checked at compile time, no newline
template <typename... Args>
void printfmt(fmt::format_string<Args...> format, Args&&... args) {
    logger_detail::Buffer out;
    fmt::vformat_to(fmt::appender(out), format, fmt::make_format_args(args...));
    logger_detail::write_to(stdout, out);
}

// Writes everything printed so far
inline void flush() { std::fflush(stdout); }

// -------------------------------- Logging ------------------------------------

// Messages below this level are skipped
inline void set_level(LogLevel level) {
    logger_detail::g_level.store(level, std::memory_order_relaxed);
}

template <typename... Args>
void debug(const Args&... args) {
    logger_detail::log(LogLevel::DEBUG, args...);
}

template <typename... Args>
void info(const Args&... args) {
    logger_detail::log(LogLevel::INFO, args...);
}

template <typename... Args>
void warn(const Args&... args) {
    logger_detail::log(LogLevel::WARN, args...);
}

template <typename... Args>
void error(const Args&... args) {
    logger_detail::log(LogLevel::ERROR, args...);
}

template <typename... Args>
void fatal(const Args&... args) {
    logger_detail::log(LogLevel::FATAL, args...);
}
