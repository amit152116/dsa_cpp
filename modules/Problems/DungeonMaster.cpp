// Shortest path through a grid, where 1 is free and 0 is rock.
// Idea: breadth-first search reaches every cell on a shortest path. Remember
// the cell before each one, then walk back from the destination.
// Time: O(n * m), space: O(n * m)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

/*
You are trapped in a 3D dungeon and need to find the quickest way out!
The dungeon is composed of unit cubes which may or may not be filled with rock.
It takes one minute to move one unit north, south, east, west, up or down. You
cannot move diagonally and the maze is surrounded by solid rock on all sides.

This version has a single level, so it is a 2D grid.
*/
using Grid = vector<vector<int>>;
using Cell = pair<int, int>;  // {row, column}

// Direction vector for north, west, south and east
const vector<Cell> DIRECTIONS = {
    {1,  0 },
    {-1, 0 },
    {0,  1 },
    {0,  -1}
};

auto is_free(const Grid& grid, int x, int y) -> bool {
    int n = grid.size();
    int m = grid[0].size();
    return x >= 0 && y >= 0 && x < n && y < m && grid[x][y] == 1;
}

// Returns the cells from source to destination, or nothing if there is no path
auto shortest_path(const Grid& grid, Cell source,
                   Cell destination) -> vector<Cell> {
    const Cell unvisited = {-1, -1};
    vector<vector<Cell>> parent(grid.size(),
                                vector<Cell>(grid[0].size(), unvisited));
    if (!is_free(grid, source.first, source.second)) { return {}; }

    queue<Cell> st;
    st.push(source);
    parent[source.first][source.second] = source;
    while (!st.empty()) {
        Cell current = st.front();
        st.pop();
        if (current == destination) {
            vector<Cell> path = {current};
            while (current != source) {
                current = parent[current.first][current.second];
                path.push_back(current);
            }
            reverse(path.begin(), path.end());
            return path;
        }
        for (auto [dx, dy] : DIRECTIONS) {
            int x = current.first + dx;
            int y = current.second + dy;
            if (!is_free(grid, x, y) || parent[x][y] != unvisited) { continue; }
            parent[x][y] = current;
            st.emplace(x, y);
        }
    }
    return {};
}

// Number of steps, or -1. Lowers the distances until nothing changes.
auto brute_force(const Grid& grid, Cell source, Cell destination) -> int {
    const int inf = 1000;
    int n = grid.size();
    int m = grid[0].size();
    vector<vector<int>> dist(n, vector<int>(m, inf));
    if (grid[source.first][source.second] == 1) {
        dist[source.first][source.second] = 0;
    }
    for (int round = 0; round < n * m; round++) {
        for (int x = 0; x < n; x++) {
            for (int y = 0; y < m; y++) {
                for (auto [dx, dy] : DIRECTIONS) {
                    if (is_free(grid, x, y) && is_free(grid, x + dx, y + dy)) {
                        dist[x][y] = min(dist[x][y], dist[x + dx][y + dy] + 1);
                    }
                }
            }
        }
    }
    int steps = dist[destination.first][destination.second];
    return steps >= inf ? -1 : steps;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 1 + generator() % 5;
        int m = 1 + generator() % 5;
        Grid grid(n, vector<int>(m));
        for (auto& row : grid) {
            for (auto& cell : row) {
                cell = generator() % 4 == 0 ? 0 : 1;
            }
        }
        Cell source(generator() % n, generator() % m);
        Cell destination(generator() % n, generator() % m);
        auto name = fmt::format("{} to {} in {}", source, destination, grid);

        auto path = shortest_path(grid, source, destination);
        check_equal(static_cast<int>(path.size()) - 1,
                    brute_force(grid, source, destination), name);
        if (path.empty()) { continue; }
        check_equal(path.front(), source, "start of " + name);
        check_equal(path.back(), destination, "end of " + name);
        for (size_t j = 0; j < path.size(); j++) {
            auto [x, y] = path[j];
            check_equal(is_free(grid, x, y), true, "free cells of " + name);
            if (j == 0) { continue; }
            int distance =
                abs(x - path[j - 1].first) + abs(y - path[j - 1].second);
            check_equal(distance, 1, "step of " + name);
        }
    }
}

// Prints every cell of the path at its place in the grid
void print_path(vector<Cell> path) {
    sort(path.begin(), path.end());
    int row = 0;
    int col = 0;
    for (auto [x, y] : path) {
        if (row != x) {
            print();
            row = x;
            col = 0;
        }
        put(string(y - col, '\t'));
        col = y;
        printfmt("({},{})", x, y);
    }
    print();
}

void demo() {
    Grid grid = {
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1},
        {1, 0, 1, 0, 1, 1, 1, 0, 1, 1},
        {1, 1, 1, 0, 1, 1, 0, 1, 0, 1},
        {0, 0, 0, 0, 1, 0, 0, 0, 0, 1},
        {1, 1, 1, 0, 1, 1, 1, 0, 1, 0},
        {1, 0, 1, 1, 1, 1, 0, 1, 0, 0},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1},
        {1, 1, 0, 0, 0, 0, 1, 0, 0, 1}
    };
    auto path = shortest_path(grid, {0, 0}, {8, 1});
    if (path.empty()) {
        print("Not possible");
        return;
    }
    print("Steps :", path.size() - 1);
    print_path(path);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
