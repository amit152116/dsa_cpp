// Tests of utils/grid.hpp: maps, paths, recorded searches, errors and the drawn
// map.

#include "utils/check.hpp"
#include "utils/grid.hpp"

#include <bits/stdc++.h>
using namespace std;

using Path = vector<Position>;

// ------------------------------- Searches ------------------------------------

// Never more than the real cost, because every move costs at least 1
auto estimate(const Grid& grid, Position cell) -> int {
    return abs(cell.row - grid.goal().row) +
           abs(cell.column - grid.goal().column);
}

// The example in the design of grid.hpp
auto a_star(const Grid& grid) -> vector<Position> {
    using Entry = tuple<int, int, Position>;  // cost + estimate, cost, cell
    priority_queue<Entry, vector<Entry>, greater<>> queue;  // any container
    CellMap<int> cost(grid, INT_MAX);
    CellMap<Position> parent(grid);
    cost[grid.start()] = 0;
    queue.push({estimate(grid, grid.start()), 0, grid.start()});

    while (!queue.empty()) {
        auto [total, cell_cost, cell] = queue.top();
        queue.pop();
        if (cell_cost > cost[cell]) { continue; }  // outdated entry
        if (cell == grid.goal()) { return grid.path_to_goal(parent); }

        for (Position next : grid.neighbors(cell)) {  // records the visit
            int next_cost = cell_cost + grid.cost(next);
            if (next_cost >= cost[next]) { continue; }
            cost[next] = next_cost;
            parent[next] = cell;
            int left = estimate(grid, next);
            queue.push({next_cost + left, next_cost, next});
            grid.open(next, next_cost, left);  // the extra line
        }
    }
    return {};
}

auto dijkstra(const Grid& grid) -> Path {
    using Entry = pair<int, Position>;
    priority_queue<Entry, vector<Entry>, greater<>> queue;
    CellMap<int> cost(grid, INT_MAX);
    CellMap<Position> parent(grid);
    cost[grid.start()] = 0;
    queue.push({0, grid.start()});

    while (!queue.empty()) {
        auto [cell_cost, cell] = queue.top();
        queue.pop();
        if (cell_cost > cost[cell]) { continue; }
        if (cell == grid.goal()) { return grid.path_to_goal(parent); }

        for (Position next : grid.neighbors(cell)) {
            int next_cost = cell_cost + grid.cost(next);
            if (next_cost >= cost[next]) { continue; }
            cost[next] = next_cost;
            parent[next] = cell;
            queue.push({next_cost, next});
            grid.open(next, next_cost);
        }
    }
    return {};
}

// Pushes every neighbor that is not done, also with a higher cost
auto lazy_dijkstra(const Grid& grid) -> Path {
    using Entry = tuple<int, Position, Position>;  // cost, cell, parent
    priority_queue<Entry, vector<Entry>, greater<>> queue;
    CellMap<bool> is_done(grid);
    CellMap<Position> parent(grid);
    queue.push({0, grid.start(), {}});

    while (!queue.empty()) {
        auto [cell_cost, cell, before] = queue.top();
        queue.pop();
        if (is_done[cell]) { continue; }
        is_done[cell] = true;
        parent[cell] = before;
        if (cell == grid.goal()) { return grid.path_to_goal(parent); }
        for (Position next : grid.neighbors(cell)) {
            if (is_done[next]) { continue; }
            int next_cost = cell_cost + grid.cost(next);
            queue.push({next_cost, next, cell});
            grid.open(next, next_cost);
        }
    }
    return {};
}

auto bfs(const Grid& grid) -> Path {
    queue<Position> waiting;
    CellMap<bool> is_seen(grid);
    CellMap<Position> parent(grid);
    is_seen[grid.start()] = true;
    waiting.push(grid.start());

    while (!waiting.empty()) {
        Position cell = waiting.front();
        waiting.pop();
        if (cell == grid.goal()) { return grid.path_to_goal(parent); }
        for (Position next : grid.neighbors(cell)) {
            if (is_seen[next]) { continue; }
            is_seen[next] = true;
            parent[next] = cell;
            waiting.push(next);
            grid.open(next);
        }
    }
    return {};
}

auto dfs_stack(const Grid& grid) -> Path {
    vector<Position> stack = {grid.start()};
    CellMap<bool> is_visited(grid);
    CellMap<Position> parent(grid);

    while (!stack.empty()) {
        Position cell = stack.back();
        stack.pop_back();
        if (is_visited[cell]) { continue; }
        if (cell == grid.goal()) { return grid.path_to_goal(parent); }
        is_visited[cell] = true;
        for (Position next : grid.neighbors(cell)) {
            if (is_visited[next]) { continue; }
            parent[next] = cell;
            stack.push_back(next);
            grid.open(next);
        }
    }
    return {};
}

auto extend_to_goal(const Grid& grid, Path& path,
                    CellMap<bool>& is_visited) -> bool {
    Position cell = path.back();
    if (cell == grid.goal()) { return true; }
    is_visited[cell] = true;
    for (Position next : grid.neighbors(cell)) {
        if (is_visited[next]) { continue; }
        grid.open(next);
        path.push_back(next);
        if (extend_to_goal(grid, path, is_visited)) { return true; }
        path.pop_back();
    }
    return false;
}

auto dfs_recursion(const Grid& grid) -> Path {
    Path path = {grid.start()};
    CellMap<bool> is_visited(grid);
    return extend_to_goal(grid, path, is_visited) ? path : Path{};
}

// Cheapest cost without neighbors(): repeats until no cell gets cheaper.
// INT_MAX without a path.
auto brute_force_cost(const Grid& grid) -> int {
    vector<vector<int>> cost(grid.rows(), vector<int>(grid.columns(), INT_MAX));
    cost[grid.start().row][grid.start().column] = 0;
    for (bool is_changed = true; is_changed;) {
        is_changed = false;
        for (int i = 0; i < grid.rows(); i++) {
            for (int j = 0; j < grid.columns(); j++) {
                if (grid.is_wall({i, j})) { continue; }
                int best = INT_MAX;
                if (i > 0) { best = min(best, cost[i - 1][j]); }
                if (j > 0) { best = min(best, cost[i][j - 1]); }
                if (i + 1 < grid.rows()) { best = min(best, cost[i + 1][j]); }
                if (j + 1 < grid.columns()) {
                    best = min(best, cost[i][j + 1]);
                }
                if (best == INT_MAX) { continue; }
                best += grid.cost({i, j});
                if (best < cost[i][j]) {
                    cost[i][j] = best;
                    is_changed = true;
                }
            }
        }
    }
    return cost[grid.goal().row][grid.goal().column];
}

auto sample_grid() -> Grid {
    return Grid({
        "S...#...",
        "..#.#.#.",
        "..#...#.",
        "..####..",
        ".......G",
    });
}

// The type of the exception that function() ends with, and its text
auto error_of(const function<void()>& function) -> pair<string, string> {
    try {
        function();
    } catch (const out_of_range& error) {
        return {"out_of_range", error.what()};
    } catch (const invalid_argument& error) {
        return {"invalid_argument", error.what()};
    } catch (const length_error& error) {
        return {"length_error", error.what()};
    } catch (const logic_error& error) {
        return {"logic_error", error.what()};
    } catch (const runtime_error& error) {
        return {"runtime_error", error.what()};
    }
    return {"none", ""};
}

auto has(const string& text, const string& part) -> bool {
    return text.find(part) != string::npos;
}

// ----------------------------------- Map -------------------------------------

void check_map() {
    const Grid grid({"S.3", "#9G"});
    check_equal(grid.rows(), 2, "rows");
    check_equal(grid.columns(), 3, "columns");
    check_equal(grid.start(), Position{0, 0}, "start");
    check_equal(grid.goal(), Position{1, 2}, "goal");
    check_equal(grid.is_wall({1, 0}), true, "wall");
    check_equal(grid.is_wall({0, 1}), false, "no wall");
    check_equal(grid.cost({0, 0}), 1, "cost of S");
    check_equal(grid.cost({0, 1}), 1, "cost of a dot");
    check_equal(grid.cost({0, 2}), 3, "cost 3");
    check_equal(grid.cost({1, 1}), 9, "cost 9");
    check_equal(grid.cost({1, 2}), 1, "cost of G");

    const Grid open({"...", ".S.", "..G"});
    check_equal(open.neighbors({
                    1, 1
    }),
                Path{{0, 1}, {1, 2}, {2, 1}, {1, 0}}, "up, right, down, left");
    check_equal(open.neighbors({
                    0, 0
    }),
                Path{{0, 1}, {1, 0}}, "corner");
    check_equal(grid.neighbors({
                    0, 0
    }),
                Path{{0, 1}}, "without walls");

    auto map_error = [](const vector<string>& rows) {
        return error_of([&] { Grid grid(rows); }).first;
    };
    string invalid = "invalid_argument";
    check_equal(map_error({"SG"}), string("none"), "smallest map");
    check_equal(map_error({}), invalid, "empty map");
    check_equal(map_error({""}), invalid, "empty row");
    check_equal(map_error({"S.", "G"}), invalid, "uneven rows");
    check_equal(map_error({"S0G"}), invalid, "cost 0");
    check_equal(map_error({"SxG"}), invalid, "unknown character");
    check_equal(map_error({"..G"}), invalid, "no start");
    check_equal(map_error({"S.."}), invalid, "no goal");
    check_equal(map_error({"SSG"}), invalid, "two starts");
    check_equal(map_error({"SGG"}), invalid, "two goals");

    CellMap<int> cost(grid, 7);
    CellMap<Position> parent(grid);
    cost[{1, 2}] = 5;
    check_equal(cost[{1, 2}], 5, "written cell");
    check_equal(cost[{0, 2}], 7, "start value");
    check_equal(parent[{0, 0}], Position{-1, -1}, "no parent");
    for (Position outside : {
             Position{-1, 0 },
             {0,  -1},
             {2,  0 },
             {0,  3 }
    }) {
        auto name = fmt::format("{} is outside", outside);
        for (const auto& [use, function] :
             vector<pair<string, function<void()>>>{
                 {"is_wall",   [&] { (void)grid.is_wall(outside); }  },
                 {"cost",      [&] { (void)grid.cost(outside); }     },
                 {"neighbors", [&] { (void)grid.neighbors(outside); }},
                 {"CellMap",   [&] { cost[outside] = 1; }            }
        }) {
            check_equal(error_of(function).first, string("out_of_range"),
                        name + ", " + use);
        }
    }

    // Position in containers
    set<Position> cells = {
        {1, 2},
        {1, 1},
        {0, 2},
        {1, 2}
    };
    check_equal(Path(cells.begin(), cells.end()),
                Path{
                    {0, 2},
                    {1, 1},
                    {1, 2}
    },
                "row by row in a set");
    priority_queue<Position, Path, greater<>> smallest;  // needs >
    unordered_set<Position> hashed;                      // needs a hash
    for (Position cell : cells) {
        smallest.push(cell);
        hashed.insert(cell);
        hashed.insert(cell);
    }
    check_equal(smallest.top(), Position{0, 2}, "smallest cell");
    check_equal(hashed.size(), 3U, "different cells");

    mt19937 generator(1);
    for (int round = 0; round < 50; round++) {
        auto random = random_grid(3, 5, 0.5, generator, 9);
        check_equal(random.rows(), 3, "random rows");
        check_equal(random.columns(), 5, "random columns");
        check_equal(random.is_wall(random.start()), false, "random start");
    }
    int walls = 0;
    auto full = random_grid(4, 4, 1, generator);
    auto empty = random_grid(4, 4, 0, generator);
    for (int i = 0; i < 16; i++) {
        walls += full.is_wall({i / 4, i % 4}) ? 1 : 0;
        check_equal(empty.is_wall({i / 4, i % 4}), false, "no walls");
        check_equal(empty.cost({i / 4, i % 4}), 1, "no costs");
    }
    check_equal(walls, 14, "only walls");
    for (int max_cost : {1, 4, 9}) {
        set<int> costs;
        set<int> expected;
        auto random = random_grid(30, 30, 0, generator, max_cost);
        for (int i = 0; i < 900; i++) {
            costs.insert(random.cost({i / 30, i % 30}));
        }
        for (int cost = 1; cost <= max_cost; cost++) {
            expected.insert(cost);
        }
        check_equal(costs, expected, fmt::format("costs up to {}", max_cost));
    }
    for (auto [share, max_cost] : vector<pair<double, int>>{
             {0.5,  10},
             {-0.1, 1 },
             {1.1,  1 },
             {NAN,  1 },
             {0.5,  0 }
    }) {
        check_equal(error_of([&, share = share, max_cost = max_cost] {
                        random_grid(3, 3, share, generator, max_cost);
                    }).first,
                    invalid,
                    fmt::format("walls {}, max_cost {}", share, max_cost));
    }
    check_equal(error_of([&] { random_grid(1, 1, 0, generator); }).first,
                invalid, "no space for S and G");
}

void check_paths() {
    // S 3 #
    // # 2 G
    const Grid grid({"S3#", "#2G"});
    const Path valid = {
        {0, 0},
        {0, 1},
        {1, 1},
        {1, 2}
    };
    check_equal(grid.path_cost(valid), 6, "3 + 2 + 1, without the start");
    check_equal(Grid({
                         "SG"
    })
                    .path_cost({{0, 0}, {0, 1}}),
                1, "one move");

    struct Case {
        string name;
        Path path;
        string error;
        string cell;  // named in the text of the error
    };

    const vector<Case> cases = {
        {"wrong start",    {{0, 1}, {1, 1}, {1, 2}},         "logic_error", "(0,1)" },
        {"wrong end",      {{0, 0}, {0, 1}, {1, 1}},         "logic_error", "(1,1)" },
        {"gap",            {{0, 0}, {1, 1}, {1, 2}},         "logic_error", "(1,1)" },
        {"long gap",       {{0, 0}, {1, 2}},                 "logic_error", "(1,2)" },
        {"standing still",
         {{0, 0}, {0, 0}, {0, 1}, {1, 1}, {1, 2}},
         "logic_error",                                                     "(0,0)" },
        {"wall",           {{0, 0}, {1, 0}, {1, 1}, {1, 2}}, "logic_error", "(1,0)" },
        {"outside",
         {{0, 0}, {-1, 0}, {0, 0}, {0, 1}, {1, 1}, {1, 2}},
         "out_of_range",                                                    "(-1,0)"},
    };
    for (const auto& [name, path, error, cell] : cases) {
        auto by_cost = error_of([&] { (void)grid.path_cost(path); });
        auto by_record = error_of(
            [&] { record_search(grid, [&](const Grid&) { return path; }); });
        check_equal(by_cost.first, error, name + ", path_cost");
        check_equal(by_record.first, error, name + ", record_search");
        check_equal(has(by_cost.second, cell), true,
                    name + " names the cell: " + by_cost.second);
        check_equal(by_record.second, by_cost.second, name + ", same text");
    }
    check_equal(error_of([&] { (void)grid.path_cost({}); }).first,
                string("logic_error"), "cost of no path");

    CellMap<Position> parent(grid);
    parent[{1, 2}] = {1, 1};
    check_equal(error_of([&] { (void)grid.path_to_goal(parent); }).first,
                string("logic_error"), "missing parent");
    parent[{1, 1}] = {0, 1};
    parent[{0, 1}] = {1, 1};
    check_equal(error_of([&] { (void)grid.path_to_goal(parent); }).first,
                string("logic_error"), "circle");
    parent[{0, 1}] = {0, 0};
    check_equal(grid.path_to_goal(parent), valid, "path to the goal");
}

// ------------------------------- Recording -----------------------------------

void check_searches() {
    using Search = Path (*)(const Grid&);
    mt19937 generator(42);
    int unreachable = 0;
    for (int round = 0; round < 300; round++) {
        int rows = 1 + static_cast<int>(generator() % 6);
        int columns = 2 + static_cast<int>(generator() % 6);
        bool has_costs = round % 2 == 1;
        auto grid =
            random_grid(rows, columns, 0.35, generator, has_costs ? 9 : 1);
        int best = brute_force_cost(grid);
        if (best == INT_MAX) { unreachable++; }

        for (const auto& [name, search, is_cheapest] :
             vector<tuple<string, Search, bool>>{
                 {"BFS",                bfs,           !has_costs},
                 {"Dijkstra",           dijkstra,      true      },
                 {"A*",                 a_star,        true      },
                 {"lazy Dijkstra",      lazy_dijkstra, true      },
                 {"DFS with a stack",   dfs_stack,     false     },
                 {"DFS as a recursion", dfs_recursion, false     }
        }) {
            auto path = search(grid);
            check_equal(path.empty(), best == INT_MAX, name + " finds a path");
            if (!path.empty()) {
                int cost = grid.path_cost(path);
                check_equal(is_cheapest ? cost == best : cost >= best, true,
                            name + ", cost");
            }

            Path recorded;
            auto trace = record_search(grid, [&](const Grid& same_grid) {
                return recorded = search(same_grid);
            });
            check_equal(recorded, path, name + ", same path when recorded");
            check_equal(trace.steps(), trace.visited() + 1, name + ", steps");
            set<string> visits;
            for (size_t k = 1; k <= trace.visited(); k++) {
                auto text = trace.step_text(k);
                visits.insert(text.substr(0, text.find(')')));
                check_equal(has(text, "again"), false, name + ", visits once");
                if (!is_cheapest && name != "BFS") {
                    check_equal(has(text, "cost"), false, name + ", no cost");
                }
            }
            check_equal(visits.size(), trace.visited(), name + ", visits once");
        }
    }
    check_equal(unreachable > 20 && unreachable < 280, true,
                "random maps with and without a path");

    auto grid = sample_grid();
    check_equal(record_search(grid, bfs).visited(), 26U, "BFS");
    check_equal(record_search(grid, dijkstra).visited(), 26U, "Dijkstra");
    check_equal(record_search(grid, a_star).visited(), 21U, "A*");
    check_equal(record_search(grid, dfs_stack).visited(), 11U, "DFS");
}

void check_step_texts() {
    auto grid = sample_grid();
    auto by_a_star = record_search(grid, a_star);
    check_equal(by_a_star.step_text(1), string("visit (0,0)"), "start");
    check_equal(by_a_star.step_text(7), string("visit (0,3), cost 3 + 8"),
                "estimate");
    check_equal(by_a_star.step_text(22),
                string("path cost 11, visited 21 cells"), "path");
    check_equal(record_search(grid, dijkstra).step_text(2),
                string("visit (0,1), cost 1"), "no estimate");
    check_equal(record_search(grid, bfs).step_text(2), string("visit (0,1)"),
                "no cost");

    // Opened with cost 9, then with 13, and popped with 9
    auto lazy =
        record_search(Grid({"S9........G", "..........."}), lazy_dijkstra);
    vector<string> texts;
    for (size_t k = 1; k <= lazy.visited(); k++) {
        texts.push_back(lazy.step_text(k));
    }
    check_equal(ranges::count(texts, "visit (0,1), cost 9"), 1,
                "cost of the cheapest entry");

    auto costs = record_search(Grid({"S...G"}), [](const Grid& grid) {
        grid.open({0, 1}, 7);
        grid.open({0, 1}, 4, 1);  // total 5
        grid.open({0, 1}, 3, 3);  // total 6
        (void)grid.neighbors({0, 1});
        grid.open({0, 1}, 8);
        (void)grid.neighbors({0, 1});
        grid.open({0, 2}, 2);
        grid.open({0, 2});
        (void)grid.neighbors({0, 2});
        grid.open({0, 3}, 12, sqrt(18.0));
        (void)grid.neighbors({0, 3});
        return Path{};
    });
    check_equal(costs.step_text(1), string("visit (0,1), cost 4 + 1"),
                "lowest total");
    check_equal(costs.step_text(2), string("visit (0,1) again, cost 8"),
                "a visit forgets the older costs");
    check_equal(costs.step_text(3), string("visit (0,2)"), "last without cost");
    check_equal(costs.step_text(4), string("visit (0,3), cost 12 + 4.24264"),
                "rounded");

    const Grid blocked({"S.#G"});
    auto no_path = record_search(blocked, bfs);
    check_equal(no_path.steps(), 3U, "steps without a path");
    check_equal(no_path.step_text(3), string("no path, visited 2 cells"),
                "no path");
    check_equal(record_search(Grid({"S#G"}), bfs).step_text(2),
                string("no path, visited 1 cell"), "one cell");

    auto again = record_search(blocked, [](const Grid& grid) {
        grid.open({0, 1}, 5);
        (void)grid.neighbors({0, 1});
        grid.open({0, 1}, 2.5);
        (void)grid.neighbors({0, 1});
        return Path{};
    });
    check_equal(again.step_text(1), string("visit (0,1), cost 5"), "first");
    check_equal(again.step_text(2), string("visit (0,1) again, cost 2.5"),
                "again");
    check_equal(again.visited(), 2U, "counted again");
    check_equal(error_of([&] { (void)again.step_text(0); }).first,
                string("out_of_range"), "step 0 has no text");
    check_equal(error_of([&] { (void)again.step_text(4); }).first,
                string("out_of_range"), "after the last step");
}

void check_errors() {
    const Grid grid({"S.#", "..G"});
    const Grid other = grid;
    using Body = function<void(const Grid&)>;
    auto visits = [](int n) {
        return [n](const Grid& grid) {
            for (int i = 0; i < n; i++) {
                (void)grid.neighbors(grid.start());
            }
        };
    };
    const vector<tuple<string, Body, string>> cases = {
        {"nothing",            [](const Grid&) {},                                     "none"        },
        {"never opened",       [](const Grid& grid) { (void)grid.neighbors({0, 1}); },
         "logic_error"                                                                               },
        {"visit a wall",       [](const Grid& grid) { (void)grid.neighbors({0, 2}); },
         "logic_error"                                                                               },
        {"open a wall",        [](const Grid& grid) { grid.open({0, 2}); },
         "logic_error"                                                                               },
        {"open outside",       [](const Grid& grid) { grid.open({2, 0}); },
         "out_of_range"                                                                              },
        {"visit outside",
         [](const Grid& grid) { (void)grid.neighbors({2, 0}); },
         "out_of_range"                                                                              },
        {"visit another grid",
         [&](const Grid&) { (void)other.neighbors(other.start()); },
         "logic_error"                                                                               },
        {"open another grid",  [&](const Grid&) { other.open({0, 1}); },
         "logic_error"                                                                               },
        {"9,999 visits",       visits(9'999),                                          "none"        },
        {"10,000 visits",      visits(10'000),                                         "length_error"},
    };
    for (const auto& [name, body, error] : cases) {
        check_equal(error_of([&] {
                        record_search(grid, [&](const Grid& grid) {
                            body(grid);
                            return Path{};
                        });
                    }).first,
                    error, name);
        check_equal(error_of([&] {
                        record_search(grid, [&](const Grid& grid) {
                            try {
                                body(grid);
                            } catch (const exception&) {}
                            return Path{};
                        });
                    }).first,
                    error, name + ", caught by the algorithm");
    }
    auto hint = error_of([&] {
        record_search(grid,
                      [](const Grid& grid) { return grid.neighbors({0, 1}); });
    });
    check_equal(has(hint.second, "grid.open()"), true, "names the line");
    auto two_errors = error_of([&] {
        record_search(grid, [](const Grid& grid) {
            try {
                (void)grid.neighbors({0, 1});
            } catch (const exception&) {}
            grid.open({0, 2});
            return Path{};
        });
    });
    check_equal(two_errors.second, hint.second, "the first error is the cause");
    auto endless = error_of([&] {
        record_search(grid, [&](const Grid& grid) {
            visits(10'000)(grid);
            return Path{};
        });
    });
    check_equal(has(endless.second, "again and again"), true,
                "names a search without an end");

    size_t inner_visits = 0;
    auto outer = record_search(grid, [&](const Grid& grid) {
        (void)grid.neighbors(grid.start());
        inner_visits = record_search(other, bfs).visited();
        grid.open({0, 1});
        (void)grid.neighbors({0, 1});
        return Path{};
    });
    check_equal(inner_visits, 4U, "inner recording");
    check_equal(outer.visited(), 2U, "outer recording goes on");

    check_equal(error_of([&] {
                    record_search(grid, [](const Grid& grid) -> Path {
                        (void)grid.neighbors(grid.start());
                        throw runtime_error("fail");
                    });
                }).first,
                string("runtime_error"), "other exceptions pass through");
    check_equal(record_search(grid, bfs).visited(), 4U, "clean afterwards");
    grid.open({0, 2});
    check_equal(grid.neighbors({
                    0, 1
    }),
                Path{{1, 1}, {0, 0}}, "no recording, no checks");
}

// --------------------------------- Frames ------------------------------------

void check_frames() {
    auto trace = record_search(sample_grid(), a_star);
    check_equal(trace.frame(0, 80, 0),
                string("start\n"
                       "     0  1  2  3  4  5  6  7\n"
                       " 0   S  .  .  .  #  .  .  .\n"
                       " 1   .  .  #  .  #  .  #  .\n"
                       " 2   .  .  #  .  .  .  #  .\n"
                       " 3   .  .  #  #  #  #  .  .\n"
                       " 4   .  .  .  .  .  .  .  G\n"),
                "start");
    check_equal(trace.frame(7, 80, 0),
                string("step 7   visit (0,3), cost 3 + 8     "
                       "[now] (opened) o waiting + visited\n"
                       "     0  1  2  3  4  5  6  7\n"
                       " 0   S  +  + [+] #  .  .  .\n"
                       " 1   +  +  # (o) #  .  #  .\n"
                       " 2   +  o  #  .  .  .  #  .\n"
                       " 3   o  .  #  #  #  #  .  .\n"
                       " 4   .  .  .  .  .  .  .  G\n"),
                "step 7 of the design");
    check_equal(trace.frame(22, 80, 0),
                string("step 22   path cost 11, visited 21 cells     "
                       "o waiting + visited * path\n"
                       "     0  1  2  3  4  5  6  7\n"
                       " 0   S  *  +  +  #  .  .  .\n"
                       " 1   +  *  #  +  #  o  #  .\n"
                       " 2   +  *  #  +  +  +  #  .\n"
                       " 3   +  *  #  #  #  #  o  .\n"
                       " 4   +  *  *  *  *  *  *  G\n"),
                "last step of the design");
    check_equal(trace.frame(7, 13, 3),
                string("step 7   visi\n"
                       "     2  3  4\n"
                       " 0   + [+] #\n"),
                "only the cells that fit");

    // Waits before the first visit, waits again after a visit, shows costs
    auto again = record_search(Grid({"S4#G"}), [](const Grid& grid) {
        grid.open({0, 1});
        (void)grid.neighbors({0, 1});
        (void)grid.neighbors({0, 0});
        grid.open({0, 1});
        return Path{};
    });
    auto map_of = [&](size_t k) {
        auto text = again.frame(k, 80, 2);
        return text.substr(text.find('\n') + 1);
    };
    check_equal(map_of(0), string(" 0   S  o  #  G\n"), "waits at the start");
    check_equal(map_of(1), string(" 0   S [+] #  G\n"), "visited");
    check_equal(map_of(2), string(" 0  [S](o) #  G\n"), "waits again");
    check_equal(map_of(3), string(" 0   S  o  #  G\n"), "no path");
    check_equal(
        has(record_search(Grid({"S4#G"}), [](const Grid&) { return Path{}; })
                .frame(0, 80, 0),
            " 0   S  4  #  G\n"),
        true, "cell cost");

    check_equal(has(record_search(Grid({"S1G"}), bfs).frame(0, 80, 0),
                    " 0   S  .  G\n"),
                true, "cost 1 is a dot");

    string wide = "S" + string(118, '.') + "G";
    auto long_row = record_search(Grid({wide}), bfs);
    check_equal(long_row.frame(12, 18, 0),
                string("step 12   visit (0\n"
                       "     10  11  12\n"
                       " 0    + [ +]( o)\n"),
                "three digits in the index line");
    auto twelve = record_search(Grid({"S..........G"}), bfs);
    check_equal(has(twelve.frame(11, 80, 0),
                    "     0  1  2  3  4  5  6  7  8  9 10 11\n"
                    " 0   S  +  +  +  +  +  +  +  +  + [+](G)\n"),
                true, "two digits in the index line");

    for (size_t k = 0; k <= trace.steps(); k++) {
        for (auto [height, lines] : vector<pair<int, int>>{
                 {0, 7},
                 {1, 1},
                 {2, 2},
                 {3, 3},
                 {4, 4},
                 {7, 7},
                 {8, 7}
        }) {
            auto text = trace.frame(k, 80, height);
            auto name = fmt::format("step {}, height {}", k, height);
            check_equal(ranges::count(text, '\n'), lines, name);
            check_equal(has(text, "\n     "), height == 0 || height >= 3,
                        name + ", index line");
        }
    }
    for (const auto* searched : {&trace, &long_row, &twelve}) {
        for (int width = 1; width <= 80; width++) {
            for (size_t k = 0; k <= searched->steps(); k++) {
                for (int height : {0, 2, 3, 5}) {
                    auto text = searched->frame(k, width, height);
                    auto name = fmt::format("step {}, width {}, height {}", k,
                                            width, height);
                    istringstream lines(text);
                    for (string line; getline(lines, line);) {
                        check_equal(line.size() <= size_t(width), true, name);
                    }
                    if (width < 8 || k == 0) { continue; }
                    auto map = text.substr(text.find('\n'));
                    bool is_last = k == searched->steps();
                    check_equal(has(map, is_last ? "G" : "["), true,
                                name + ", visited cell or goal");
                }
            }
        }
    }
}

void self_check() {
    check_map();
    check_paths();
    check_searches();
    check_step_texts();
    check_errors();
    check_frames();
}

auto main() -> int { return run_tests(self_check); }
