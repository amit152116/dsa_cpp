#pragma once

// Internals of utils/dp_table.hpp. Include that file instead.

#include <fmt/format.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace dp_detail {

// A cell of one of the tables. Every table has its own number, from 1.
struct Source {
    size_t table = 0;
    size_t index = 0;

    friend auto operator==(const Source& a, const Source& b) -> bool {
        return a.table == b.table && a.index == b.index;
    }
};

using Sources = std::vector<Source>;

inline auto contains(const Sources& sources, const Source& source) -> bool {
    // Not std::find: in parallel mode it is slow for so few elements
    for (const auto& other : sources) {
        if (other == source) { return true; }
    }
    return false;
}

inline void add(Sources& sources, const Source& source) {
    if (!contains(sources, source)) { sources.push_back(source); }
}

struct TableInfo {
    size_t table = 0;
    size_t rows = 0;
    size_t columns = 0;
    bool is_2d = false;
};

enum class StepKind : std::uint8_t { WRITE, KEEP };

// One assignment to a cell
struct Step {
    StepKind kind{};
    Source cell;
    std::string value;
    Sources from;  // cells whose values are in the new value
    Sources read;  // other cells used since the last step
};

struct Recorder {
    static constexpr size_t max_steps = 10'000;

    std::vector<TableInfo> tables;  // in the order they were created
    std::vector<Step> steps;
    Sources reads;                             // since the last step
    std::set<std::pair<size_t, size_t>> seen;  // the same cells, to find them
    std::exception_ptr failure;  // to throw again if the algorithm catches it

    template <typename Error>
    [[noreturn]] void stop(const Error& error) {
        failure = std::make_exception_ptr(error);
        throw error;
    }

    void check_table(const Source& source) {
        for (const auto& info : tables) {
            if (info.table == source.table) { return; }
        }
        stop(std::logic_error(
            "record_table: create the table inside of the recorded function"));
    }

    void add_read(const Source& source) {
        check_table(source);
        if (seen.emplace(source.table, source.index).second) {
            reads.push_back(source);
        }
    }

    void add_step(const Source& cell, bool is_kept, std::string value,
                  const Sources& from) {
        check_table(cell);
        if (steps.size() == max_steps) {
            stop(std::length_error(fmt::format(
                "record_table: more than {} steps, use a smaller input",
                max_steps)));
        }
        Step step{is_kept ? StepKind::KEEP : StepKind::WRITE,
                  cell,
                  std::move(value),
                  from,
                  {}};
        for (const auto& source : reads) {
            if (!(source == cell) && !contains(from, source)) {
                step.read.push_back(source);
            }
        }
        steps.push_back(std::move(step));
        reads.clear();
        seen.clear();
    }
};

// The running recording, or null. Then nothing is recorded.
inline Recorder* g_recorder = nullptr;

inline size_t g_last_table = 0;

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

// Characters are shown as numbers
template <typename T>
auto to_text(const T& value) -> std::string {
    if (value == std::numeric_limits<T>::max()) { return "inf"; }
    return fmt::format("{}", +value);
}

template <typename T>
class Cell;

template <typename T>
inline constexpr bool kIsCell = false;
template <typename T>
inline constexpr bool kIsCell<Cell<T>> = true;

template <typename T>
concept Operand = kIsCell<T> || std::is_arithmetic_v<T>;

// Two operands, at least one of them a cell
template <typename A, typename B>
concept WithCell = Operand<A> && Operand<B> && (kIsCell<A> || kIsCell<B>);

template <typename T>
auto number_of(const T& operand) {
    if constexpr (kIsCell<T>) {
        return operand.value;
    } else {
        return operand;
    }
}

// The cells a value was made from: none for a plain number. Only during a
// recording.
template <typename T>
auto sources_of(const T& operand) -> Sources {
    if constexpr (kIsCell<T>) {
        return operand.sources();
    } else {
        return {};
    }
}

template <typename A, typename B>
void note_reads(const A& a, const B& b) {
    if (!g_recorder) { return; }
    for (const auto& source : sources_of(a)) {
        g_recorder->add_read(source);
    }
    for (const auto& source : sources_of(b)) {
        g_recorder->add_read(source);
    }
}

// A number that knows which cells of a table it was made from. It is either a
// cell itself (then `cell_` is set), or a value calculated from cells.
template <typename T>
class Cell {
  public:

    T value{};  // only read it: a direct change would not be recorded

    Cell() = default;

    template <typename Number>
    requires std::is_arithmetic_v<Number> Cell(Number number)
        : value(static_cast<T>(number)) {}  // NOLINT

    Cell(const Cell& other) : value(other.value) {
        if (g_recorder) { from_ = other.sources(); }
    }

    // Another number type, converted as in plain C++
    template <typename Other>
    Cell(const Cell<Other>& other)  // NOLINT
        : value(static_cast<T>(other.value)) {
        if (g_recorder) { from_ = other.sources(); }
    }

    // A value made from the cells of both operands
    template <typename A, typename B>
    Cell(T result, const A& a, const B& b) : value(result) {
        if (!g_recorder) { return; }
        from_ = sources_of(a);
        for (const auto& source : sources_of(b)) {
            add(from_, source);
        }
    }

    ~Cell() = default;

    auto operator=(const Cell& other) -> Cell& {
        if (!g_recorder) {
            value = other.value;
            from_.clear();
            return *this;
        }
        auto from = other.sources();
        if (cell_.table == 0) {
            from_ = std::move(from);
        } else {
            const bool is_kept = value == other.value && from.size() == 1 &&
                                 from.front() == cell_;
            g_recorder->add_step(cell_, is_kept, to_text(other.value), from);
        }
        value = other.value;
        return *this;
    }

    template <Operand B>
    auto operator+=(const B& b) -> Cell& {
        return *this = *this + b;
    }

    template <Operand B>
    auto operator-=(const B& b) -> Cell& {
        return *this = *this - b;
    }

    template <Operand B>
    auto operator*=(const B& b) -> Cell& {
        return *this = *this * b;
    }

    template <Operand B>
    auto operator/=(const B& b) -> Cell& {
        return *this = *this / b;
    }

    template <Operand B>
    auto operator%=(const B& b) -> Cell& {
        return *this = *this % b;
    }

    // Use sources_of()
    [[nodiscard]] auto sources() const -> Sources {
        if (cell_.table == 0) {
            for (const auto& source : from_) {
                g_recorder->check_table(source);
            }
            return from_;
        }
        g_recorder->add_read(cell_);
        return {cell_};
    }

  private:

    template <typename>
    friend class Cells;

    Source cell_;
    Sources from_;
};

// The operators calculate with the plain numbers. So the result has the same
// type as in plain C++: 1LL * dp[0] is a Cell<long long>.
template <typename A, typename B>
requires WithCell<A, B> auto operator+(const A& a, const B& b) {
    const auto result = number_of(a) + number_of(b);
    return Cell<std::remove_const_t<decltype(result)>>(result, a, b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator-(const A& a, const B& b) {
    const auto result = number_of(a) - number_of(b);
    return Cell<std::remove_const_t<decltype(result)>>(result, a, b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator*(const A& a, const B& b) {
    const auto result = number_of(a) * number_of(b);
    return Cell<std::remove_const_t<decltype(result)>>(result, a, b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator/(const A& a, const B& b) {
    const auto result = number_of(a) / number_of(b);
    return Cell<std::remove_const_t<decltype(result)>>(result, a, b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator%(const A& a, const B& b) {
    const auto result = number_of(a) % number_of(b);
    return Cell<std::remove_const_t<decltype(result)>>(result, a, b);
}

template <typename T>
auto operator-(const Cell<T>& a) {
    const auto result = -a.value;
    return Cell<std::remove_const_t<decltype(result)>>(result, a, a);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator==(const A& a, const B& b) -> bool {
    note_reads(a, b);
    return number_of(a) == number_of(b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator<(const A& a, const B& b) -> bool {
    note_reads(a, b);
    return number_of(a) < number_of(b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator>(const A& a, const B& b) -> bool {
    note_reads(a, b);
    return number_of(a) > number_of(b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator<=(const A& a, const B& b) -> bool {
    note_reads(a, b);
    return number_of(a) <= number_of(b);
}

template <typename A, typename B>
requires WithCell<A, B> auto operator>=(const A& a, const B& b) -> bool {
    note_reads(a, b);
    return number_of(a) >= number_of(b);
}

// The cells of a table with one or more rows
template <typename T>
class Cells {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>,
                  "A Table needs a number type");

  public:

    Cells(size_t rows, size_t columns, bool is_2d, T start)
        : rows_(rows), columns_(columns), cells_(rows * columns) {
        const size_t table = ++g_last_table;
        for (size_t i = 0; i < cells_.size(); i++) {
            cells_[i].value = start;
            cells_[i].cell_ = {table, i};
        }
        if (g_recorder) {
            g_recorder->tables.push_back({table, rows, columns, is_2d});
        }
    }

    // A copy would have cells of the other table
    Cells(const Cells&) = delete;
    auto operator=(const Cells&) -> Cells& = delete;
    Cells(Cells&&) noexcept = default;
    auto operator=(Cells&&) noexcept -> Cells& = default;
    ~Cells() = default;

    // After a move there are none
    [[nodiscard]] auto rows() const -> size_t {
        return cells_.empty() && columns_ != 0 ? 0 : rows_;
    }

    [[nodiscard]] auto columns() const -> size_t { return columns_; }

    [[nodiscard]] auto size() const -> size_t { return cells_.size(); }

    auto at(size_t row, size_t column) -> Cell<T>& {
        return cells_[row * columns_ + column];
    }

    auto at(size_t row, size_t column) const -> const Cell<T>& {
        return cells_[row * columns_ + column];
    }

  private:

    size_t rows_;
    size_t columns_;
    std::vector<Cell<T>> cells_;
};

inline auto check_index(std::ptrdiff_t index, size_t size,
                        const char* what) -> size_t {
    if (index < 0 || static_cast<size_t>(index) >= size) {
        throw std::out_of_range(fmt::format(
            "Table: {} {} is outside, there are {}", what, index, size));
    }
    return static_cast<size_t>(index);
}

}  // namespace dp_detail
