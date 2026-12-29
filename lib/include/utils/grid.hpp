#pragma once

#include "utils/detail/grid_impl.hpp"
#include "utils/player.hpp"

#include <fmt/format.h>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <functional>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Path searches on a map, one visited cell at a time
// -----------------------------------------------------------------------------
// Usage: write the map as text, and call grid.open() where a cell is pushed.
//     const Grid grid({
//         "S..#",      // S start, G goal, # wall
//         ".5.G",      // . costs 1 to enter, 1 to 9 cost that much
//     });
//
//     auto bfs(const Grid& grid) -> vector<Position> {
//         queue<Position> waiting;               // any container
//         CellMap<bool> is_seen(grid);           // one value per cell
//         CellMap<Position> parent(grid);
//         ...
//             if (cell == grid.goal()) { return grid.path_to_goal(parent); }
//             for (Position next : grid.neighbors(cell)) {  // a visit
//                 ...
//                 waiting.push(next);
//                 grid.open(next);               // now waiting
//             }
//         ...
//         return {};                             // no path
//     }
//
//     replay_search(grid, bfs);
//
//     // Without showing it, for checks:
//     auto trace = record_search(grid, bfs);
//     trace.visited();                           // number of visits
//
// grid.open(next, cost) also shows the cost when the cell is visited, and
// grid.open(next, cost, estimate) shows "cost 3 + 8" for A*.
//
// If a cell is opened again while it waits, the lowest cost is shown, like the
// entry that a priority_queue returns first. So do not pass a cost with a
// stack.
//
// One step is one call of neighbors(), with all cells opened until the next
// one. So call it once per visited cell, and not to rebuild the path. In a
// recursive DFS, a cell opened after going back is shown with the last visited
// cell.
//
// The last step shows the returned path. Moves go up, right, down and left.
// Pass the grid by reference: a copy is another grid.
//
// More than 10,000 steps are an error. Without a recording, open() does
// nothing.
// -----------------------------------------------------------------------------

// A cell of the map. The default is outside of every map.
struct Position {
    int row = -1;
    int column = -1;

    friend auto operator==(const Position& a, const Position& b) -> bool {
        return a.row == b.row && a.column == b.column;
    }

    // Row by row
    friend auto operator<(const Position& a, const Position& b) -> bool {
        return a.row != b.row ? a.row < b.row : a.column < b.column;
    }

    friend auto operator>(const Position& a, const Position& b) -> bool {
        return b < a;
    }
};

// For unordered_set and unordered_map
template <>
struct std::hash<Position> {
    auto operator()(const Position& cell) const noexcept -> size_t {
        return std::hash<long long>{}(cell.row * 1'000'003LL + cell.column);
    }
};

// Prints a position as (2,4)
template <>
struct fmt::formatter<Position> {
    constexpr auto parse(format_parse_context& context) {
        return context.begin();
    }

    template <typename Context>
    auto format(const Position& cell, Context& context) const {
        return fmt::format_to(context.out(), "({},{})", cell.row, cell.column);
    }
};

template <typename T>
class CellMap;

class Grid {
  public:

    explicit Grid(std::vector<std::string> rows) : map_(std::move(rows)) {
        if (map_.empty() || map_[0].empty()) { stop_map("it is empty"); }
        for (int i = 0; i < this->rows(); i++) {
            if (map_[i].size() != map_[0].size()) {
                stop_map("its rows have different lengths");
            }
            for (int j = 0; j < columns(); j++) {
                const char symbol = map_[i][j];
                if (symbol == 'S') { set_once(start_, {i, j}, "S"); }
                if (symbol == 'G') { set_once(goal_, {i, j}, "G"); }
                if (std::string("SG#.123456789").find(symbol) ==
                    std::string::npos) {
                    stop_map(fmt::format("unknown character '{}'", symbol));
                }
            }
        }
        if (start_ == Position{}) { stop_map("it has no S"); }
        if (goal_ == Position{}) { stop_map("it has no G"); }
    }

    [[nodiscard]] auto rows() const -> int {
        return static_cast<int>(map_.size());
    }

    [[nodiscard]] auto columns() const -> int {
        return static_cast<int>(map_[0].size());
    }

    [[nodiscard]] auto start() const -> Position { return start_; }

    [[nodiscard]] auto goal() const -> Position { return goal_; }

    [[nodiscard]] auto is_wall(Position cell) const -> bool {
        return symbol(cell) == '#';
    }

    // Cost of entering the cell
    [[nodiscard]] auto cost(Position cell) const -> int {
        const char symbol = this->symbol(cell);
        return symbol >= '1' && symbol <= '9' ? symbol - '0' : 1;
    }

    // The cells up, right, down and left, without walls. Records the visit.
    [[nodiscard]] auto neighbors(Position cell) const -> std::vector<Position> {
        if (auto* recorder = grid_detail::g_recorder) {
            check_use(*recorder, cell);
            recorder->add_visit(index_of(cell), fmt::format("{}", cell));
        }
        static_cast<void>(index_of(cell));  // checks the position
        std::vector<Position> result;
        for (const Position move : {
                 Position{-1, 0 },
                 Position{0,  1 },
                 Position{1,  0 },
                 Position{0,  -1}
        }) {
            const Position next{cell.row + move.row, cell.column + move.column};
            if (is_inside(next) && !is_wall(next)) { result.push_back(next); }
        }
        return result;
    }

    // The cell waits to be visited
    void open(Position cell) const { record_open(cell, {}); }

    template <typename Cost>
    void open(Position cell, Cost cost) const {
        if (!grid_detail::g_recorder) { return; }
        record_open(cell, {true, static_cast<double>(cost),
                           fmt::format(", cost {}", short_text(cost))});
    }

    template <typename Cost, typename Estimate>
    void open(Position cell, Cost cost, Estimate estimate) const {
        if (!grid_detail::g_recorder) { return; }
        record_open(
            cell,
            {true, static_cast<double>(cost) + static_cast<double>(estimate),
             fmt::format(", cost {} + {}", short_text(cost),
                         short_text(estimate))});
    }

    // From the start to the goal. parent[cell] is the cell before it.
    [[nodiscard]] auto path_to_goal(const CellMap<Position>& parent) const
        -> std::vector<Position>;

    // Cost of all entered cells, so without the start. An error if the path is
    // empty or not valid.
    [[nodiscard]] auto path_cost(const std::vector<Position>& path) const
        -> int {
        if (path.empty()) {
            throw std::logic_error("Grid: an empty path has no cost");
        }
        check_path(path);
        int sum = 0;
        for (size_t i = 1; i < path.size(); i++) {
            sum += cost(path[i]);
        }
        return sum;
    }

  private:

    template <typename>
    friend class CellMap;
    friend class SearchTrace;
    template <typename Function>
    friend auto record_search(const Grid& grid, Function function);

    [[noreturn]] static void stop_map(const std::string& problem) {
        throw std::invalid_argument("Grid: wrong map, " + problem);
    }

    static void set_once(Position& target, Position cell, const char* symbol) {
        if (!(target == Position{})) {
            stop_map(fmt::format("it has more than one {}", symbol));
        }
        target = cell;
    }

    [[nodiscard]] auto is_inside(Position cell) const -> bool {
        return cell.row >= 0 && cell.row < rows() && cell.column >= 0 &&
               cell.column < columns();
    }

    [[nodiscard]] auto outside(Position cell) const -> std::out_of_range {
        return std::out_of_range(
            fmt::format("Grid: {} is outside of the map with {} rows and {} "
                        "columns",
                        cell, rows(), columns()));
    }

    // Cells are numbered row by row
    [[nodiscard]] auto index_of(Position cell) const -> size_t {
        if (!is_inside(cell)) { throw outside(cell); }
        return static_cast<size_t>(cell.row) * map_[0].size() +
               static_cast<size_t>(cell.column);
    }

    [[nodiscard]] auto symbol(Position cell) const -> char {
        const size_t index = index_of(cell);
        return map_[index / map_[0].size()][index % map_[0].size()];
    }

    // Throws if the path is not a way from the start to the goal
    void check_path(const std::vector<Position>& path) const {
        auto stop = [](Position cell, const char* problem) {
            throw std::logic_error(
                fmt::format("Grid: wrong path, {} {}", cell, problem));
        };
        for (size_t i = 0; i < path.size(); i++) {
            const Position cell = path[i];
            if (is_wall(cell)) { stop(cell, "is a wall"); }
            if (i == 0) {
                if (!(cell == start_)) { stop(cell, "is not the start"); }
                continue;
            }
            const Position last = path[i - 1];
            if (std::abs(cell.row - last.row) +
                    std::abs(cell.column - last.column) !=
                1) {
                stop(cell, "is not next to the cell before it");
            }
        }
        if (!(path.back() == goal_)) { stop(path.back(), "is not the goal"); }
    }

    void check_use(grid_detail::Recorder& recorder, Position cell) const {
        if (recorder.grid != this) {
            recorder.stop(std::logic_error(
                "record_search: the algorithm uses another grid than the "
                "recorded one. Pass the grid by reference"));
        }
        if (!is_inside(cell)) { recorder.stop(outside(cell)); }
        if (is_wall(cell)) {
            recorder.stop(std::logic_error(
                fmt::format("record_search: {} is a wall", cell)));
        }
    }

    // Fractions with 6 digits, so that the header stays short
    template <typename Number>
    static auto short_text(Number number) -> std::string {
        if constexpr (std::is_floating_point_v<Number>) {
            return fmt::format("{:.6g}", number);
        } else {
            return fmt::format("{}", number);
        }
    }

    void record_open(Position cell, grid_detail::Waiting entry) const {
        if (auto* recorder = grid_detail::g_recorder) {
            check_use(*recorder, cell);
            recorder->add_open(index_of(cell), std::move(entry));
        }
    }

    std::vector<std::string> map_;
    Position start_;
    Position goal_;
};

// One value per cell of a grid: cost[cell]. Records nothing.
template <typename T>
class CellMap {
  public:

    explicit CellMap(const Grid& grid, T start = {})
        : rows_(grid.rows()),
          columns_(grid.columns()),
          values_(grid.map_.size() * grid.map_[0].size(), start) {}

    // Not T&, because vector<bool> has no real references
    auto operator[](Position cell) -> typename std::vector<T>::reference {
        return values_[index_of(cell)];
    }

    auto operator[](Position cell) const ->
        typename std::vector<T>::const_reference {
        return values_[index_of(cell)];
    }

  private:

    [[nodiscard]] auto index_of(Position cell) const -> size_t {
        if (cell.row < 0 || cell.row >= rows_ || cell.column < 0 ||
            cell.column >= columns_) {
            throw std::out_of_range(
                fmt::format("CellMap: {} is outside of the map", cell));
        }
        return static_cast<size_t>(cell.row) * static_cast<size_t>(columns_) +
               static_cast<size_t>(cell.column);
    }

    int rows_;
    int columns_;
    std::vector<T> values_;
};

inline auto Grid::path_to_goal(const CellMap<Position>& parent) const
    -> std::vector<Position> {
    std::vector<Position> path = {goal_};
    while (!(path.back() == start_)) {
        const Position before = parent[path.back()];
        if (!is_inside(before)) {
            throw std::logic_error(
                fmt::format("Grid: {} has no parent", path.back()));
        }
        if (path.size() == map_.size() * map_[0].size()) {
            throw std::logic_error("Grid: the parents form a circle");
        }
        path.push_back(before);
    }
    std::reverse(path.begin(), path.end());
    return path;
}

// For self-checks. `walls` is the share of walls from 0 to 1. The cells cost 1
// to `max_cost`, at most 9. A path may not exist.
inline auto random_grid(int rows, int columns, double walls,
                        std::mt19937& generator, int max_cost = 1) -> Grid {
    if (rows < 1 || columns < 1 || (rows == 1 && columns == 1)) {
        throw std::invalid_argument("random_grid: no space for S and G");
    }
    if (!(walls >= 0 && walls <= 1) || max_cost < 1 || max_cost > 9) {
        throw std::invalid_argument(
            "random_grid: walls must be 0 to 1, and max_cost 1 to 9");
    }
    std::bernoulli_distribution is_wall(walls);
    std::uniform_int_distribution<int> cost(1, max_cost);
    std::vector<std::string> map(rows, std::string(columns, '.'));
    for (auto& row : map) {
        for (char& symbol : row) {
            const int cell_cost = cost(generator);
            if (cell_cost > 1) { symbol = static_cast<char>('0' + cell_cost); }
            if (is_wall(generator)) { symbol = '#'; }
        }
    }
    const int cells = rows * columns;
    const int start =
        std::uniform_int_distribution<int>(0, cells - 1)(generator);
    const int distance =
        std::uniform_int_distribution<int>(1, cells - 1)(generator);
    const int goal = (start + distance) % cells;
    map[start / columns][start % columns] = 'S';
    map[goal / columns][goal % columns] = 'G';
    return Grid(std::move(map));
}

class SearchTrace {
  public:

    SearchTrace(Grid grid, grid_detail::Recorder recorder,
                std::vector<Position> path)
        : grid_(std::move(grid)),
          opened_first_(std::move(recorder.opened_first)),
          visits_(std::move(recorder.visits)),
          path_(std::move(path)) {}

    // All visits, and the last step with the path
    [[nodiscard]] auto steps() const -> size_t { return visits_.size() + 1; }

    // A cell that is visited twice counts twice
    [[nodiscard]] auto visited() const -> size_t { return visits_.size(); }

    // What happened in step k, for example "visit (0,3), cost 3 + 8". The first
    // step is 1.
    [[nodiscard]] auto step_text(size_t k) const -> std::string {
        if (k == steps()) {
            const auto count = fmt::format("visited {} cell{}", visited(),
                                           visited() == 1 ? "" : "s");
            return path_.empty() ? "no path, " + count
                                 : fmt::format("path cost {}, {}",
                                               grid_.path_cost(path_), count);
        }
        const auto& visit = visits_.at(k - 1);
        return fmt::format("visit {}{}{}", position_of(visit.cell),
                           visit.is_again ? " again" : "", visit.costs);
    }

    // The map after k steps as text. Every line is cut to `width` characters,
    // and only the columns that fit are shown. `height` is the most lines to
    // return, with the header and the column indexes: 0 means no limit, 1 only
    // the header, 2 the header and the row of the visited cell, and more also
    // the column indexes and other rows.
    [[nodiscard]] auto frame(size_t k, int width,
                             int height) const -> std::string {
        const bool is_visit = k > 0 && k < steps();
        const size_t columns = grid_.map_[0].size();
        const size_t marked =
            is_visit ? visits_.at(k - 1).cell
                     : grid_.index_of(k == 0 ? grid_.start() : grid_.goal());
        const auto symbols = symbols_at(k);
        std::vector<bool> is_opened(symbols.size());
        if (is_visit) {
            for (const size_t cell : visits_[k - 1].opened) {
                is_opened[cell] = true;
            }
        }

        // A cell is one character and two marks. Longer indexes need more.
        const size_t label_width = digits(grid_.map_.size() - 1);
        const size_t index_width = std::max<size_t>(2, digits(columns - 1));
        const size_t left = label_width + 3;
        const size_t room = std::max(static_cast<size_t>(width), left) - left;
        const size_t shown =
            std::clamp<size_t>(room / (index_width + 1), 1, columns);
        const size_t current = marked % columns;
        const size_t first =
            std::min(current - std::min(current, shown / 2), columns - shown);

        std::string indexes(left, ' ');
        for (size_t j = first; j < first + shown; j++) {
            indexes += fmt::format("{:>{}} ", j, index_width);
        }
        std::vector<std::string> rows;
        for (size_t i = 0; i < grid_.map_.size(); i++) {
            std::string row = fmt::format(" {:>{}}  ", i, label_width);
            for (size_t j = first; j < first + shown; j++) {
                const size_t cell = i * columns + j;
                const char* cell_marks = !is_visit       ? "  "
                                       : cell == marked  ? "[]"
                                       : is_opened[cell] ? "()"
                                                         : "  ";
                row += fmt::format("{}{:>{}}{}", cell_marks[0], symbols[cell],
                                   index_width - 1, cell_marks[1]);
            }
            rows.push_back(without_end_spaces(row));
        }
        return player_detail::fit(header(k), rows, marked / columns, width,
                                  height, without_end_spaces(indexes));
    }

  private:

    static auto digits(size_t number) -> size_t {
        return fmt::formatted_size("{}", number);
    }

    static auto without_end_spaces(std::string text) -> std::string {
        text.erase(text.find_last_not_of(' ') + 1);
        return text;
    }

    [[nodiscard]] auto position_of(size_t cell) const -> Position {
        const size_t columns = grid_.map_[0].size();
        return {static_cast<int>(cell / columns),
                static_cast<int>(cell % columns)};
    }

    [[nodiscard]] auto header(size_t k) const -> std::string {
        if (k == 0) { return "start"; }
        return fmt::format("step {}   {}     {}", k, step_text(k),
                           k == steps() ? "o waiting + visited * path"
                                        : "[now] (opened) o waiting + visited");
    }

    // The character of every cell after k steps
    [[nodiscard]] auto symbols_at(size_t k) const -> std::string {
        std::string symbols;
        for (const auto& row : grid_.map_) {
            symbols += row;
        }
        const std::string map = symbols;
        for (char& symbol : symbols) {
            if (symbol == '1') { symbol = '.'; }
        }

        for (const size_t cell : opened_first_) {
            symbols[cell] = 'o';
        }
        for (size_t i = 0; i < std::min(k, visits_.size()); i++) {
            symbols[visits_[i].cell] = '+';
            for (const size_t cell : visits_[i].opened) {
                symbols[cell] = 'o';
            }
        }
        if (k == steps()) {
            for (const Position cell : path_) {
                symbols[grid_.index_of(cell)] = '*';
            }
        }
        for (const Position cell : {grid_.start(), grid_.goal()}) {
            symbols[grid_.index_of(cell)] = map[grid_.index_of(cell)];
        }
        return symbols;
    }

    Grid grid_;
    std::vector<size_t> opened_first_;
    std::vector<grid_detail::Visit> visits_;
    std::vector<Position> path_;
};

// Runs function(grid), which returns a path, and records every visited cell.
// Throws if the path is not valid, or if the grid is not used as described at
// the top of this file.
template <typename Function>
auto record_search(const Grid& grid, Function function) {
    grid_detail::Recorder recorder(grid, grid.map_.size() * grid.map_[0].size(),
                                   grid.index_of(grid.start()));
    std::vector<Position> path;
    {
        grid_detail::Recording recording(recorder);
        path = function(grid);
    }
    // The algorithm may have caught the error
    if (recorder.failure) { std::rethrow_exception(recorder.failure); }
    if (!path.empty()) { grid.check_path(path); }
    return SearchTrace(grid, std::move(recorder), std::move(path));
}

// Records function(grid), then steps through the search. See utils/player.hpp
// for the keys.
template <typename Function>
void replay_search(const Grid& grid, Function function) {
    const auto trace = record_search(grid, std::move(function));
    play(trace.steps(), [&trace](size_t k) {
        const auto [width, height] = player_detail::frame_size();
        return trace.frame(k, width, height);
    });
}
