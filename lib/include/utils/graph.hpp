#pragma once

#include "utils/logger.hpp"

#include <random>
#include <set>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Graphs as adjacency lists
// -----------------------------------------------------------------------------
// Usage:
//     Graph graph = directed_graph(3, {{0, 1}, {1, 2}});
//     for (int neighbor : graph[0]) { ... }
//
// Vertices are 0 to n - 1, and every vertex has an entry, even without edges.
// For vertices that start at 1, pass n + 1 and ignore vertex 0.
// -----------------------------------------------------------------------------

using Edge = std::pair<int, int>;

// Sorts by weight first
struct WeightedEdge {
    int weight;
    int u;
    int v;

    auto operator<(const WeightedEdge& other) const -> bool {
        return weight < other.weight;
    }
};

using Graph = std::vector<std::set<int>>;
using WeightedGraph =
    std::vector<std::set<std::pair<int, int>>>;  // {v, weight}

inline auto directed_graph(int n, const std::vector<Edge>& edges) -> Graph {
    Graph graph(n);
    for (auto [u, v] : edges) {
        graph[u].insert(v);
    }
    return graph;
}

inline auto undirected_graph(int n, const std::vector<Edge>& edges) -> Graph {
    Graph graph(n);
    for (auto [u, v] : edges) {
        graph[u].insert(v);
        graph[v].insert(u);
    }
    return graph;
}

inline auto directed_graph(int n, const std::vector<WeightedEdge>& edges)
    -> WeightedGraph {
    WeightedGraph graph(n);
    for (auto [weight, u, v] : edges) {
        graph[u].insert({v, weight});
    }
    return graph;
}

inline auto undirected_graph(int n, const std::vector<WeightedEdge>& edges)
    -> WeightedGraph {
    WeightedGraph graph(n);
    for (auto [weight, u, v] : edges) {
        graph[u].insert({v, weight});
        graph[v].insert({u, weight});
    }
    return graph;
}

// Prints one line per vertex: "0 -> 1 5 6"
inline void print_graph(const Graph& graph) {
    for (size_t u = 0; u < graph.size(); u++) {
        print(u, "->", fmt::join(graph[u], " "));
    }
}

// ---------------------------- For self-checks --------------------------------

// m random edges between n >= 2 vertices. No self-loops, duplicates possible.
inline auto random_edges(int n, int m,
                         std::mt19937& generator) -> std::vector<Edge> {
    std::vector<Edge> edges;
    while (static_cast<int>(edges.size()) < m) {
        int u = static_cast<int>(generator() % n);
        int v = static_cast<int>(generator() % n);
        if (u != v) { edges.emplace_back(u, v); }
    }
    return edges;
}

// Same, with weights in [min_weight, max_weight]
inline auto random_weighted_edges(int n, int m, int min_weight, int max_weight,
                                  std::mt19937& generator)
    -> std::vector<WeightedEdge> {
    std::uniform_int_distribution<int> weight(min_weight, max_weight);
    std::vector<WeightedEdge> edges;
    for (auto [u, v] : random_edges(n, m, generator)) {
        edges.push_back({weight(generator), u, v});
    }
    return edges;
}

// result[u][v] is true if a path with at least one edge leads from u to v
inline auto reachability(const Graph& graph) -> std::vector<std::vector<bool>> {
    size_t n = graph.size();
    std::vector<std::vector<bool>> reach(n, std::vector<bool>(n));
    for (size_t u = 0; u < n; u++) {
        for (int v : graph[u]) {
            reach[u][v] = true;
        }
    }
    for (size_t k = 0; k < n; k++) {
        for (size_t i = 0; i < n; i++) {
            for (size_t j = 0; j < n; j++) {
                if (reach[i][k] && reach[k][j]) { reach[i][j] = true; }
            }
        }
    }
    return reach;
}
