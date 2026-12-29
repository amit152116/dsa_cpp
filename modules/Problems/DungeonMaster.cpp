// Shortest path through a dungeon with rocks.
// Idea: breadth-first search reaches every cell on a shortest path. Remember
// the cell before each one, then walk back from the destination.
// Time: O(n * m), space: O(n * m)

#include "utils/check.hpp"
#include "utils/grid.hpp"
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

// Returns the cells from start to goal, or nothing if there is no path
auto shortest_path(const Grid& grid) -> vector<Position> {
    queue<Position> waiting;
    CellMap<bool> is_seen(grid);
    CellMap<Position> parent(grid);
    waiting.push(grid.start());
    is_seen[grid.start()] = true;

    while (!waiting.empty()) {
        Position current = waiting.front();
        waiting.pop();
        if (current == grid.goal()) { return grid.path_to_goal(parent); }

        for (Position next : grid.neighbors(current)) {
            if (is_seen[next]) { continue; }
            is_seen[next] = true;
            parent[next] = current;
            waiting.push(next);
            grid.open(next);
        }
    }
    return {};
}

// Number of steps, or -1. Lowers the distances until nothing changes.
auto brute_force(const Grid& grid) -> int {
    const int inf = 1000;
    int n = grid.rows();
    int m = grid.columns();
    vector<vector<int>> dist(n, vector<int>(m, inf));
    dist[grid.start().row][grid.start().column] = 0;
    for (int round = 0; round < n * m; round++) {
        for (int x = 0; x < n; x++) {
            for (int y = 0; y < m; y++) {
                if (grid.is_wall({x, y})) { continue; }
                // Rocks keep the distance inf
                int best = inf;
                if (x > 0) { best = min(best, dist[x - 1][y]); }
                if (y > 0) { best = min(best, dist[x][y - 1]); }
                if (x + 1 < n) { best = min(best, dist[x + 1][y]); }
                if (y + 1 < m) { best = min(best, dist[x][y + 1]); }
                dist[x][y] = min(dist[x][y], best + 1);
            }
        }
    }
    int steps = dist[grid.goal().row][grid.goal().column];
    return steps >= inf ? -1 : steps;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 1 + generator() % 5;
        int m = 2 + generator() % 5;
        auto grid = random_grid(n, m, 0.25, generator);
        auto path = shortest_path(grid);
        // path_cost() also checks that the path is valid
        check_equal(path.empty() ? -1 : grid.path_cost(path), brute_force(grid),
                    fmt::format("map {} with {} rows and {} columns", i, n, m));
    }
}

void demo() {
    const Grid grid({
        "S#....#...",
        ".#.#...#..",
        "...#..#.#.",
        "####.####.",
        "...#...#.#",
        ".#....#.##",
        ".########.",
        ".#....#...",
        ".G####.##.",
    });
    replay_search(grid, shortest_path);

    auto path = shortest_path(grid);
    if (path.empty()) {
        print("Not possible");
        return;
    }
    print("Steps :", path.size() - 1);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
