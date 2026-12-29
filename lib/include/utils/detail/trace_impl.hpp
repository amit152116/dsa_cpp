#pragma once

// Internals of utils/trace.hpp. Include that file instead.

#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

enum class StepKind : std::uint8_t { COMPARE, SWAP, WRITE };

// One thing the algorithm did. An empty index means outside the array.
template <typename T>
struct Step {
    StepKind kind{};
    std::optional<size_t> a_index;
    std::optional<size_t> b_index;
    T a{};             // COMPARE: left value. WRITE: the new value
    T b{};             // COMPARE: right value
    size_t reads = 0;  // reads before this step
};

namespace trace_detail {

template <typename T>
class Traced;

template <typename T>
struct Recorder {
    uintptr_t begin = 0;  // memory of the traced array
    uintptr_t end = 0;
    uintptr_t capacity_end = 0;
    std::vector<Step<T>> steps;
    size_t reads = 0;
    bool resized = false;

    // Notices a replaced buffer, also if the algorithm puts it back later.
    // Called whenever an element does something.
    const std::vector<Traced<T>>* array = nullptr;

    void check_array() {
        const auto data = reinterpret_cast<uintptr_t>(array->data());
        const auto size = array->size() * sizeof(Traced<T>);
        if (data != begin || size != end - begin) { resized = true; }
    }
};

// The running recording, or null. Then nothing is logged.
template <typename T>
inline Recorder<T>* g_recorder = nullptr;

// Records while it lives, also if the algorithm throws
template <typename T>
class Recording {
  public:

    explicit Recording(Recorder<T>& recorder) : previous_(g_recorder<T>) {
        g_recorder<T> = &recorder;
    }

    ~Recording() { g_recorder<T> = previous_; }

    Recording(const Recording&) = delete;
    auto operator=(const Recording&) -> Recording& = delete;

  private:

    Recorder<T>* previous_;
};

// Behaves like a T, but logs what happens to it. It does not convert to T, so
// that `int pivot = arr[0]` is a compile error instead of missing steps.
template <typename T>
class Traced {
  public:

    T value{};

    Traced() = default;

    Traced(const T& initial) : value(initial) {}  // NOLINT: like a T

    // There are no move operations, so moves are logged like copies
    Traced(const Traced& other) : value(other.value) {
        if (g_recorder<T> && other.index()) { g_recorder<T>->reads++; }
    }

    auto operator=(const Traced& other) -> Traced& {
        value = other.value;
        if (g_recorder<T>) {
            if (other.index()) { g_recorder<T>->reads++; }
            log_write();
        }
        return *this;
    }

    // Only a resize destroys an element inside the array's memory
    ~Traced() {
        if (!g_recorder<T>) { return; }
        g_recorder<T>->check_array();
        if (address() >= g_recorder<T>->begin &&
            address() < g_recorder<T>->capacity_end) {
            g_recorder<T>->resized = true;
        }
    }

    friend auto operator==(const Traced& a, const Traced& b) -> bool {
        log_compare(a, b);
        return a.value == b.value;
    }

    // Not <=>, because clang-format breaks it into "<= >" here
    friend auto operator<(const Traced& a, const Traced& b) -> bool {
        log_compare(a, b);
        return a.value < b.value;
    }

    friend auto operator>(const Traced& a, const Traced& b) -> bool {
        log_compare(a, b);
        return a.value > b.value;
    }

    friend auto operator<=(const Traced& a, const Traced& b) -> bool {
        log_compare(a, b);
        return a.value <= b.value;
    }

    friend auto operator>=(const Traced& a, const Traced& b) -> bool {
        log_compare(a, b);
        return a.value >= b.value;
    }

    // Found by swap(arr[i], arr[j]), before std::swap
    friend void swap(Traced& a, Traced& b) {
        std::swap(a.value, b.value);
        if (!g_recorder<T>) { return; }
        if (a.index() && b.index()) {
            log(StepKind::SWAP, a, b);
        } else {
            a.log_write();
            b.log_write();
        }
    }

  private:

    [[nodiscard]] auto address() const -> uintptr_t {
        return reinterpret_cast<uintptr_t>(this);
    }

    // Position in the traced array, empty if it is somewhere else
    [[nodiscard]] auto index() const -> std::optional<size_t> {
        auto& recorder = *g_recorder<T>;
        recorder.check_array();
        if (address() < recorder.begin || address() >= recorder.end) {
            return std::nullopt;
        }
        return (address() - recorder.begin) / sizeof(Traced);
    }

    static void log(StepKind kind, const Traced& a, const Traced& b) {
        auto& recorder = *g_recorder<T>;
        recorder.steps.push_back(
            {kind, a.index(), b.index(), a.value, b.value, recorder.reads});
    }

    static void log_compare(const Traced& a, const Traced& b) {
        if (g_recorder<T>) { log(StepKind::COMPARE, a, b); }
    }

    void log_write() const {
        if (index()) { log(StepKind::WRITE, *this, *this); }
    }
};

// ------------------------------- Drawing -------------------------------------

// Characters are escaped, because a newline or tab would break the frame
template <typename T>
auto to_text(const T& value) -> std::string {
    if constexpr (std::is_same_v<T, char>) {
        return fmt::format("{:?}", value);
    } else {
        return fmt::format("{}", value);
    }
}

template <typename T>
auto describe(const Step<T>& step) -> std::string {
    auto operand = [](const std::optional<size_t>& index, const T& value) {
        return index ? fmt::format("[{}]", *index)
                     : fmt::format("outside ({})", to_text(value));
    };
    auto a = operand(step.a_index, step.a);
    auto b = operand(step.b_index, step.b);
    switch (step.kind) {
        case StepKind::COMPARE: return fmt::format("compare {} and {}", a, b);
        case StepKind::SWAP   : return fmt::format("swap {} and {}", a, b);
        case StepKind::WRITE:
            return fmt::format("write {} to {}", to_text(step.a), a);
    }
    return "";
}

// One line per element: index, bar, value, and < if the step uses it.
// Bars shrink to fit into `width`. The step can be null.
template <typename T>
auto draw_rows(const std::vector<T>& values, const Step<T>* step,
               int width) -> std::vector<std::string> {
    if (values.empty()) { return {"empty array"}; }

    int value_width = 0;
    double base = 0;  // bars start here
    double top = 0;
    for (const auto& value : values) {
        value_width =
            std::max(value_width, static_cast<int>(to_text(value).size()));
        base = std::min(base, static_cast<double>(value));
        top = std::max(top, static_cast<double>(value));
    }
    const int index_width =
        static_cast<int>(fmt::formatted_size("{}", values.size() - 1));
    const int label_width = index_width + 4;  // " [i] "
    const int marker_width = 4;               // "   <"
    const int room =
        std::max(1, width - label_width - value_width - 1 - marker_width);
    const double scale = top - base > room ? room / (top - base) : 1;

    std::vector<std::string> rows;
    std::vector<int> widths;
    for (size_t i = 0; i < values.size(); i++) {
        const auto length = static_cast<int>(
            std::lround((static_cast<double>(values[i]) - base) * scale));
        std::string row = fmt::format(" [{:>{}}] ", i, index_width);
        for (int j = 0; j < length; j++) {
            row += "█";
        }
        const auto value = (length > 0 ? " " : "") + to_text(values[i]);
        rows.push_back(row + value);
        widths.push_back(label_width + length + static_cast<int>(value.size()));
    }

    const int widest = *std::max_element(widths.begin(), widths.end());
    for (size_t i = 0; i < rows.size(); i++) {
        if (step && (step->a_index == i || step->b_index == i)) {
            rows[i] +=
                std::string(static_cast<size_t>(widest - widths[i] + 3), ' ') +
                "<";
        }
    }
    return rows;
}

}  // namespace trace_detail
