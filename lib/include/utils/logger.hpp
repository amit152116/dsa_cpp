#pragma once

#include "utils/detail/logger_impl.hpp"

#include <string>
#include <string_view>
#include <vector>

// -----------------------------------------------------------------------------
// Printing, input and logging
// -----------------------------------------------------------------------------
// Usage:
//     print("Sorted:", arr);           // Sorted: [1, 2, 3]
//     print(fmt::join(arr, " "));      // 1 2 3
//     put(i, ' ');                     // no separator, no newline
//     printfmt("{:>5.2f}|\n", 3.14159);  // format string, no newline
//
//     int n = input<int>("Size: ");    // asks again if it is not a number
//     input_to(x, y);                  // fills variables, false at the end
//     auto arr = input_vector<int>(n);
//     string name = input_line("Name: ");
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
//
// Input reads numbers, char, bool and std::string. On a terminal a wrong value
// is asked for again; from a file or pipe it stops the program with an error.
// -----------------------------------------------------------------------------

// ------------------------------- Printing ------------------------------------

// Prints the arguments separated by spaces, then a newline
// (Args&& and not const Args&, or fmt::print would compete for fmt::join)
template <typename... Args>
void print(Args&&... args) {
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

// -------------------------------- Input --------------------------------------

// Reads one value, with an optional prompt: int n = input<int>("Size: ");
// Stops the program if the input ends.
template <typename T>
auto input(std::string_view prompt = "") -> T {
    T value{};
    if (!logger_detail::read_value(prompt, value)) {
        logger_detail::stop_input("Unexpected end of input");
    }
    return value;
}

// Fills several variables: input_to(x, y). Returns false at the end of the
// input, so it also works as a loop condition: while (input_to(x)) { ... }
template <typename... Args>
auto input_to(Args&... values) -> bool {
    return (logger_detail::read_value("", values) && ...);
}

// Reads n values
template <typename T>
auto input_vector(size_t n, std::string_view prompt = "") -> std::vector<T> {
    std::vector<T> values;
    values.reserve(n);
    for (size_t i = 0; i < n; i++) {
        values.push_back(input<T>(i == 0 ? prompt : ""));
    }
    return values;
}

// Reads a whole line, including its spaces
inline auto input_line(std::string_view prompt = "") -> std::string {
    put(prompt);
    flush();
    std::string line;
    if (!logger_detail::read_line(line)) {
        logger_detail::stop_input("Unexpected end of input");
    }
    return line;
}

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
