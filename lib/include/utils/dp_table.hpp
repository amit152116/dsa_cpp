#pragma once

#include "utils/detail/dp_table_impl.hpp"
#include "utils/player.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <string>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Tables for dynamic programming that show how they were filled
// -----------------------------------------------------------------------------
// Usage: write Table<int> instead of vector<int>, the formulas stay the same.
//     auto fewest_coins(int sum, const vector<int>& coins) -> int {
//         Table<int> dp(sum + 1, INT_MAX);       // size, start value
//         dp[0] = 0;
//         ...
//         dp[i] = min(dp[i], 1 + dp[i - coin]);
//         ...
//         return dp[sum].value;                  // .value is the plain number
//     }
//     Table2D<int> dp(rows, columns);            // dp[i][j]
//
//     replay_table([] { fewest_coins(6, {1, 3, 4}); });
//
//     // Without showing it, for checks:
//     auto trace = record_table([] { fewest_coins(6, {1, 3, 4}); });
//     trace.step_text(13);                       // write dp[6] = 2 from dp[3]
//
// Every assignment to a cell is one step. The picture marks the [written] cell,
// the cells the value came (from), and those that were only <read>, for example
// the losers of a min. "keep" means that the cell itself won. A dot is a cell
// without a step so far, and inf is the largest value of the type.
//
// Formulas give the same results as with a vector, also with mixed types such
// as 1LL * dp[i] * dp[j] % mod. A value remembers its cells, so keep it in
// `auto`:
//     auto best = dp[i - 1];                     // int does not compile
//     table_cell<int> best = 0;                  // or with a start value
//     best = max<table_cell<int>>(dp[i], 0);     // min and max with a number
// There is no begin(), end() or ++: use an index loop and += 1.
//
// Create the table inside of the recorded function. It has a fixed size, checks
// every index, and cannot be copied: pass it by reference.
//
// A marked cell shows its value of now. That can differ from the value that was
// used, if the cell changed in between: auto old = dp[0]; dp[0] = 9; dp[1] =
// old;
//
// More than 10,000 steps are an error. A Table is several times slower than a
// vector, also without a recording. Use a vector to time an algorithm.
// -----------------------------------------------------------------------------

template <typename T>
using table_cell = dp_detail::Cell<T>;

template <typename T>
class Table {
  public:

    explicit Table(size_t size, T start = {}) : cells_(1, size, false, start) {}

    [[nodiscard]] auto size() const -> size_t { return cells_.size(); }

    auto operator[](std::ptrdiff_t i) -> table_cell<T>& {
        return cells_.at(0, dp_detail::check_index(i, size(), "index"));
    }

    auto operator[](std::ptrdiff_t i) const -> const table_cell<T>& {
        return cells_.at(0, dp_detail::check_index(i, size(), "index"));
    }

  private:

    dp_detail::Cells<T> cells_;
};

template <typename T>
class Table2D {
    // What dp[i] returns, so that dp[i][j] works
    template <typename Cells, typename Cell>
    class Row {
      public:

        Row(Cells& cells, size_t row, size_t columns)
            : cells_(cells), row_(row), columns_(columns) {}

        auto operator[](std::ptrdiff_t j) const -> Cell& {
            return cells_.at(row_,
                             dp_detail::check_index(j, columns_, "column"));
        }

      private:

        Cells& cells_;
        size_t row_;
        size_t columns_;
    };

    using Cells = dp_detail::Cells<T>;

  public:

    Table2D(size_t rows, size_t columns, T start = {})
        : cells_(rows, columns, true, start) {}

    [[nodiscard]] auto rows() const -> size_t { return cells_.rows(); }

    [[nodiscard]] auto columns() const -> size_t { return cells_.columns(); }

    auto operator[](std::ptrdiff_t i) -> Row<Cells, table_cell<T>> {
        return {cells_, dp_detail::check_index(i, rows(), "row"), columns()};
    }

    auto operator[](std::ptrdiff_t i) const
        -> Row<const Cells, const table_cell<T>> {
        return {cells_, dp_detail::check_index(i, rows(), "row"), columns()};
    }

  private:

    Cells cells_;
};

class TableTrace {
  public:

    explicit TableTrace(dp_detail::Recorder recorder)
        : tables_(std::move(recorder.tables)),
          steps_(std::move(recorder.steps)) {}

    [[nodiscard]] auto steps() const -> size_t { return steps_.size(); }

    // What happened in step k, for example "write dp[6] = 2 from dp[3]". The
    // first step is 1.
    [[nodiscard]] auto step_text(size_t k) const -> std::string {
        const auto& step = steps_.at(k - 1);
        const auto target = name(step.cell) + " = " + step.value;
        if (step.kind == dp_detail::StepKind::KEEP) {
            return "keep " + target + list(", read ", step.read);
        }
        return "write " + target + list(" from ", step.from);
    }

    // The table of step k after k steps, row by row. "." is a cell without a
    // step so far.
    [[nodiscard]] auto cells_at(size_t k) const -> std::vector<std::string> {
        const auto& table = tables_[number_of(steps_.at(k - 1).cell)];
        std::vector<std::string> cells(table.rows * table.columns, ".");
        for (size_t i = 0; i < k; i++) {
            const auto& step = steps_[i];
            if (step.cell.table == table.table) {
                cells[step.cell.index] = step.value;
            }
        }
        return cells;
    }

    // The table after k steps as text. Every line is cut to `width` characters,
    // and only the columns that fit are shown. `height` is the most lines to
    // return, with the header and the column indexes: 0 means no limit, 1 only
    // the header, 2 the header and the row of the written cell, and more also
    // the column indexes and other rows.
    [[nodiscard]] auto frame(size_t k, int width,
                             int height) const -> std::string {
        if (k == 0) {
            return player_detail::fit("start", {}, 0, width, height);
        }

        const auto& step = steps_.at(k - 1);
        const auto& table = tables_[number_of(step.cell)];
        const auto cells = cells_at(k);
        const size_t cell_width = widest_value(table);
        const size_t current = step.cell.index % table.columns;

        std::vector<std::string> labels;
        for (size_t i = 0; i < table.rows; i++) {
            labels.push_back(
                table.is_2d ? fmt::format(" {:>{}} ", i, digits(table.rows - 1))
                            : fmt::format(" {} ", name(table)));
        }

        // The columns around the written cell that fit, at least that one
        const size_t room =
            static_cast<size_t>(width) -
            std::min(static_cast<size_t>(width), labels[0].size());
        const size_t shown =
            std::clamp<size_t>(room / (cell_width + 2), 1, table.columns);
        const size_t first = std::min(current - std::min(current, shown / 2),
                                      table.columns - shown);

        std::string indexes(labels[0].size(), ' ');
        for (size_t j = first; j < first + shown; j++) {
            indexes += fmt::format(" {:>{}} ", j, cell_width);
        }
        std::vector<std::string> rows;
        for (size_t i = 0; i < table.rows; i++) {
            std::string row = labels[i];
            for (size_t j = first; j < first + shown; j++) {
                const size_t index = i * table.columns + j;
                const char* marks = marks_of(step, {table.table, index});
                row += fmt::format("{}{:>{}}{}", marks[0], cells[index],
                                   cell_width, marks[1]);
            }
            rows.push_back(without_end_spaces(row));
        }
        const auto header = fmt::format(
            "step {}   {:<35} [written] (from) <read>", k, step_text(k));
        return player_detail::fit(header, rows, step.cell.index / table.columns,
                                  width, height, without_end_spaces(indexes));
    }

  private:

    static auto digits(size_t number) -> size_t {
        return fmt::formatted_size("{}", number);
    }

    static auto without_end_spaces(std::string text) -> std::string {
        text.erase(text.find_last_not_of(' ') + 1);
        return text;
    }

    // The characters around a cell
    static auto marks_of(const dp_detail::Step& step,
                         const dp_detail::Source& cell) -> const char* {
        if (cell == step.cell) { return "[]"; }
        if (dp_detail::contains(step.from, cell)) { return "()"; }
        return dp_detail::contains(step.read, cell) ? "<>" : "  ";
    }

    // Position in tables_
    [[nodiscard]] auto number_of(const dp_detail::Source& cell) const
        -> size_t {
        size_t number = 0;
        while (tables_.at(number).table != cell.table) {
            number++;
        }
        return number;
    }

    // dp for the first table, then dp#2
    [[nodiscard]] auto name(const dp_detail::TableInfo& table) const
        -> std::string {
        const size_t number = number_of({table.table, 0});
        return number == 0 ? "dp" : fmt::format("dp#{}", number + 1);
    }

    // dp[6] or dp[1][2]
    [[nodiscard]] auto name(const dp_detail::Source& cell) const
        -> std::string {
        const auto& table = tables_[number_of(cell)];
        if (!table.is_2d) {
            return fmt::format("{}[{}]", name(table), cell.index);
        }
        return fmt::format("{}[{}][{}]", name(table),
                           cell.index / table.columns,
                           cell.index % table.columns);
    }

    // At most three cells, then "and 2 more". Empty without cells.
    [[nodiscard]] auto list(const std::string& start,
                            const dp_detail::Sources& cells) const
        -> std::string {
        if (cells.empty()) { return ""; }
        std::string text = start;
        const size_t shown = std::min<size_t>(cells.size(), 3);
        for (size_t i = 0; i < shown; i++) {
            text += (i == 0 ? "" : ", ") + name(cells[i]);
        }
        if (cells.size() > shown) {
            text += fmt::format(" and {} more", cells.size() - shown);
        }
        return text;
    }

    // Of the whole recording, so that the columns do not move
    [[nodiscard]] auto widest_value(const dp_detail::TableInfo& table) const
        -> size_t {
        size_t widest = digits(table.columns - 1);
        for (const auto& step : steps_) {
            if (step.cell.table == table.table) {
                widest = std::max(widest, step.value.size());
            }
        }
        return widest;
    }

    std::vector<dp_detail::TableInfo> tables_;
    std::vector<dp_detail::Step> steps_;
};

// Runs function() and records every assignment to a Table created in it.
// Throws std::length_error after 10,000 steps, and std::logic_error if a table
// from outside is used.
template <typename Function>
auto record_table(Function function) -> TableTrace {
    dp_detail::Recorder recorder;
    {
        dp_detail::Recording recording(recorder);
        static_cast<void>(function());
    }
    // The algorithm may have caught the error
    if (recorder.failure) { std::rethrow_exception(recorder.failure); }
    return TableTrace(std::move(recorder));
}

// Records function(), then steps through the table. See utils/player.hpp for
// the keys.
template <typename Function>
void replay_table(Function function) {
    const auto trace = record_table(std::move(function));
    play(trace.steps(), [&trace](size_t k) {
        const auto [width, height] = player_detail::frame_size();
        return trace.frame(k, width, height);
    });
}
