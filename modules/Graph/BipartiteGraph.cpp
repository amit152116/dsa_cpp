// Tells whether the nodes of an undirected graph can get two colors so that no
// edge connects equal colors.
// Idea: DFS gives every neighbor the other color, until one already has the
// wrong color.
// Time: O(V + E), space: O(V)

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto is_bipartite_graph(const Graph& graph, vector<bool>& visited, int node,
                        vector<int>& set, int color) -> bool {
    if (set[node] != -1 and set[node] != color) { return false; }
    set[node] = color;
    if (visited[node]) { return true; }
    visited[node] = true;
    for (auto i : graph[node]) {
        if (!is_bipartite_graph(graph, visited, i, set, color ^ 1)) {
            return false;
        }
    }
    return true;
}

// Fills colors with 0 and 1. They are incomplete if the result is false.
auto is_bipartite(const Graph& graph, vector<int>& colors) -> bool {
    vector<bool> visited(graph.size());
    colors.assign(graph.size(), -1);
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && !is_bipartite_graph(graph, visited, i, colors, 0)) {
            return false;
        }
    }
    return true;
}

// Tries every way to split the vertices into two groups
auto brute_force_bipartite(int n, const vector<Edge>& edges) -> bool {
    for (int groups = 0; groups < 1 << n; groups++) {
        bool valid = true;
        for (auto [u, v] : edges) {
            if ((groups >> u & 1) == (groups >> v & 1)) { valid = false; }
        }
        if (valid) { return true; }
    }
    return false;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        auto name = fmt::format("{} vertices, {}", n, edges);
        vector<int> colors;
        bool bipartite = is_bipartite(undirected_graph(n, edges), colors);
        check_equal(bipartite, brute_force_bipartite(n, edges), name);
        for (auto [u, v] : edges) {
            if (bipartite) {
                check_equal(colors[u] + colors[v], 1, "colors of " + name);
            }
        }
    }
}

void demo() {
    vector<Edge> edges = {
        {0, 1},
        {0, 6},
        {1, 2},
        {1, 4},
        {2, 6},
        {3, 2},
        {5, 3},
        {4, 3}
    };
    vector<int> colors;
    if (is_bipartite(undirected_graph(7, edges), colors)) {
        print("Color of Graph :", fmt::join(colors, " "));
    } else {
        print("Not Bipartite Graph");
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
