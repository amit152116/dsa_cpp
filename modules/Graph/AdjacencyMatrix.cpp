// Stores an undirected graph as a matrix instead of adjacency lists.
// Idea: matrix[u][v] is 1 if there is an edge. Finding an edge takes O(1), but
// listing the neighbors of a node takes O(V).
// Time: O(V^2 + E) to build, space: O(V^2)

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto adjacency_matrix(int n, const vector<Edge>& edges) -> vector<vector<int>> {
    vector<vector<int>> matrix(n, vector<int>(n, 0));
    for (auto [x, y] : edges) {
        matrix[x][y] = 1;
        matrix[y][x] = 1;
    }
    return matrix;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        Graph graph = undirected_graph(n, edges);
        auto matrix = adjacency_matrix(n, edges);
        for (int u = 0; u < n; u++) {
            for (int v = 0; v < n; v++) {
                check_equal(matrix[u][v] == 1, graph[u].contains(v),
                            fmt::format("{}-{} in {}", u, v, edges));
            }
        }
    }
}

void demo() {
    vector<Edge> edges = {
        {0, 1},
        {0, 6},
        {0, 5},
        {1, 2},
        {1, 4},
        {2, 6},
        {3, 2},
        {5, 3},
        {4, 3}
    };
    for (const auto& row : adjacency_matrix(7, edges)) {
        print(fmt::join(row, " "));
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
