// Tells whether a graph has a cycle.
// Idea: in a directed graph, DFS finds a node that is still on the current
// path. In an undirected graph it finds any visited node except the parent.
// Disjoint sets find an edge between two nodes that are already connected.
// Time: O(V + E), space: O(V)

#include "../DataStructures/DisjointSet.hpp"
#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Directed graph
auto find_directed_cycle(const Graph& graph, vector<bool>& visited, int node,
                         vector<bool>& stack) -> bool {
    stack[node] = true;

    visited[node] = true;
    for (auto i : graph[node]) {
        if (stack[i]) { return true; }
        if (!visited[i] && find_directed_cycle(graph, visited, i, stack)) {
            return true;
        }
    }

    stack[node] = false;
    return false;
}

auto has_directed_cycle(const Graph& graph) -> bool {
    vector<bool> visited(graph.size());
    vector<bool> stack(graph.size());
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && find_directed_cycle(graph, visited, i, stack)) {
            return true;
        }
    }
    return false;
}

// Undirected graph
auto find_undirected_cycle(const Graph& graph, vector<bool>& visited, int node,
                           int parent) -> bool {
    visited[node] = true;
    for (auto i : graph[node]) {
        if (i != parent) {
            if (visited[i]) { return true; }
            if (find_undirected_cycle(graph, visited, i, node)) { return true; }
        }
    }
    return false;
}

auto has_undirected_cycle(const Graph& graph) -> bool {
    vector<bool> visited(graph.size());
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && find_undirected_cycle(graph, visited, i, -1)) {
            return true;
        }
    }
    return false;
}

// Cycle detection using disjoint sets. Every edge must be listed once.
auto has_cycle_disjoint_set(const vector<Edge>& edges) -> bool {
    DisjointSet disjoint_set;
    for (auto [u, v] : edges) {
        if (disjoint_set.find_set(u) == disjoint_set.find_set(v)) {
            return true;
        }
        disjoint_set.union_sets(u, v);
    }
    return false;
}

void check_directed(int n, const vector<Edge>& edges) {
    Graph graph = directed_graph(n, edges);
    auto reach = reachability(graph);
    bool cycle = false;
    for (int node = 0; node < n; node++) {
        cycle = cycle || reach[node][node];
    }
    check_equal(has_directed_cycle(graph), cycle,
                fmt::format("directed, {} vertices, {}", n, edges));
}

void check_undirected(int n, const vector<Edge>& random) {
    Graph graph = undirected_graph(n, random);
    auto reach = reachability(graph);
    vector<Edge> edges;  // every edge once
    size_t components = 0;
    for (int u = 0; u < n; u++) {
        bool first = true;  // the lowest node of its component
        for (int v = 0; v < u; v++) {
            if (reach[u][v]) { first = false; }
            if (graph[u].contains(v)) { edges.emplace_back(v, u); }
        }
        if (first) { components++; }
    }
    // A graph without cycles has n - components edges
    bool cycle = edges.size() + components > static_cast<size_t>(n);
    auto name = fmt::format("undirected, {} vertices, {}", n, edges);
    check_equal(has_undirected_cycle(graph), cycle, name);
    check_equal(has_cycle_disjoint_set(edges), cycle, "disjoint set, " + name);
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        check_directed(n, edges);
        check_undirected(n, edges);
    }
}

void demo() {
    vector<Edge> edges = {
        {2,  0 },
        {2,  1 },
        {1,  3 },
        {0,  3 },
        {4,  0 },
        {4,  3 },
        {4,  5 },
        {3,  7 },
        {3,  6 },
        {6,  8 },
        {7,  8 },
        {7,  9 },
        {5,  10},
        {5,  9 },
        {10, 9 },
        {9,  12},
        {9,  11},
        {8,  11}
    };
    print("Directed graph :", has_directed_cycle(directed_graph(13, edges))
                                  ? "Cycle Detected"
                                  : "No Cycle Detected");
    print("Undirected graph :",
          has_undirected_cycle(undirected_graph(13, edges))
              ? "Cycle Detected"
              : "No Cycle Detected");
    print("Undirected graph (disjoint set) :", has_cycle_disjoint_set(edges)
                                                   ? "Cycle Detected"
                                                   : "No Cycle Detected");
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
