#pragma once

// Internals of utils/recursion.hpp. Include that file instead.

#include "utils/logger.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

namespace recursion_detail {

enum class StepKind : std::uint8_t { CALL, RETURN, THROW };

struct Step {
    StepKind kind{};
    size_t call = 0;  // index in Recorder::calls
};

struct Call {
    std::string name;  // with arguments: fib(4)
    std::optional<size_t> parent;
    size_t depth = 1;
    bool is_repeated = false;
    std::optional<std::string> result;
};

struct Recorder {
    static constexpr size_t max_calls = 10'000;

    std::vector<Call> calls;  // in the order they started
    std::vector<Step> steps;
    std::unordered_set<std::string> names;  // keys of all calls
    std::optional<size_t> current;
    bool is_full = false;

    [[noreturn]] static void stop() {
        throw std::length_error(
            fmt::format("record_calls: more than {} calls, use a smaller input",
                        max_calls));
    }

    // The key is the same for calls with the same name and arguments
    auto start(std::string name, const std::string& key) -> size_t {
        if (calls.size() == max_calls) {
            is_full = true;
            stop();
        }
        Call call;
        call.is_repeated = !names.insert(key).second;
        call.name = std::move(name);
        call.parent = current;
        call.depth = current ? calls[*current].depth + 1 : 1;
        calls.push_back(std::move(call));
        current = calls.size() - 1;
        steps.push_back({StepKind::CALL, *current});
        return *current;
    }

    void end(size_t call, bool threw) {
        if (threw) { calls[call].result.reset(); }
        steps.push_back({threw ? StepKind::THROW : StepKind::RETURN, call});
        current = calls[call].parent;
    }
};

// The running recording, or null. Then nothing is recorded.
inline Recorder* g_recorder = nullptr;

// Records while it lives, also if the algorithm throws
class Recording {
  public:

    explicit Recording(Recorder& recorder) : previous_(g_recorder) {
        g_recorder = &recorder;
    }

    ~Recording() { g_recorder = previous_; }

    Recording(const Recording&) = delete;
    auto operator=(const Recording&) -> Recording& = delete;

  private:

    Recorder* previous_;
};

// Length of the UTF-8 character at the start of the text. 0 if it is invalid or
// a control character.
inline auto printable_length(std::string_view text) -> size_t {
    auto byte = [&](size_t i) { return static_cast<unsigned char>(text[i]); };
    const unsigned first = byte(0);
    if (first < 0x80U) { return first >= 0x20U && first != 0x7fU ? 1 : 0; }
    if (first < 0xc2U || first > 0xf4U) { return 0; }
    const size_t length = first < 0xe0U ? 2 : first < 0xf0U ? 3 : 4;
    if (text.size() < length) { return 0; }
    for (size_t i = 1; i < length; i++) {
        if ((byte(i) & 0xc0U) != 0x80U) { return 0; }
    }
    // U+0080 to U+009F are control characters too
    return first == 0xc2U && byte(1) < 0xa0U ? 0 : length;
}

// The text that print() would show. Control characters and invalid bytes are
// escaped, because they would break the frame. So is the backslash, to tell
// them from normal text.
template <typename T>
auto to_text(const T& value) -> std::string {
    logger_detail::Buffer buffer;
    logger_detail::append(buffer, value);
    std::string_view rest(buffer.data(), buffer.size());
    std::string text;
    while (!rest.empty()) {
        const size_t length = printable_length(rest);
        if (rest[0] == '\n') {
            text += "\\n";
        } else if (rest[0] == '\t') {
            text += "\\t";
        } else if (rest[0] == '\\') {
            text += "\\\\";
        } else if (length == 0) {
            text +=
                fmt::format("\\x{:02x}", static_cast<unsigned char>(rest[0]));
        } else {
            text += rest.substr(0, length);
        }
        rest.remove_prefix(std::max<size_t>(length, 1));
    }
    return text;
}

// Lives as long as the call that created it with TRACE_CALL
class CallGuard {
  public:

    template <typename... Args>
    explicit CallGuard(const char* function, const Args&... args)
        : recorder_(g_recorder) {
        if (!recorder_) { return; }
        const std::vector<std::string> texts = {to_text(args)...};
        // No text contains a zero byte, so it separates them without doubt
        const std::string_view separator("\0", 1);
        call_ = recorder_->start(
            fmt::format("{}({})", function, fmt::join(texts, ", ")),
            fmt::format("{}{}{}", function, separator,
                        fmt::join(texts, separator)));
        exceptions_ = std::uncaught_exceptions();
    }

    ~CallGuard() {
        if (!recorder_) { return; }
        // One more exception than at the start: this call is ending by it
        recorder_->end(call_, std::uncaught_exceptions() > exceptions_);
    }

    CallGuard(const CallGuard&) = delete;
    auto operator=(const CallGuard&) -> CallGuard& = delete;

    // Stores the result until the call ends, and passes the value on
    template <typename T>
    auto result(T&& value) -> T&& {
        if (recorder_) { recorder_->calls[call_].result = to_text(value); }
        return std::forward<T>(value);
    }

  private:

    Recorder* recorder_;
    size_t call_ = 0;
    int exceptions_ = 0;
};

}  // namespace recursion_detail
