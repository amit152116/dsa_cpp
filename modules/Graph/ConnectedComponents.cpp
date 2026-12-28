// Sizes of the connected components of an undirected graph.
// Idea: a DFS visits exactly one component, so start one at every node that is
// not visited yet.
// Time: O(V + E), space: O(V)

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto component_size(const Graph& graph, vector<bool>& visited,
                    int node) -> int {
    int x = 1;
    visited[node] = true;
    for (auto i : graph[node]) {
        if (!visited[i]) { x += component_size(graph, visited, i); }
    }
    return x;
}

auto component_sizes(const Graph& graph) -> vector<int> {
    vector<bool> visited(graph.size());
    vector<int> sizes;
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i]) { sizes.push_back(component_size(graph, visited, i)); }
    }
    return sizes;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        Graph graph = undirected_graph(n, edges);
        auto reach = reachability(graph);
        vector<int> sizes;
        for (int u = 0; u < n; u++) {
            int size = 1;
            bool first = true;  // the lowest node of its component
            for (int v = 0; v < n; v++) {
                if (u == v || !reach[u][v]) { continue; }
                size++;
                if (v < u) { first = false; }
            }
            if (first) { sizes.push_back(size); }
        }
        check_equal(component_sizes(graph), sizes,
                    fmt::format("{} vertices, {}", n, edges));
    }
}

void demo() {
    vector<Edge> edges = {
        {0, 1},
        {1, 2},
        {2, 0},
        {3, 4},
        {5, 6}
    };
    Graph graph = undirected_graph(8, edges);
    print_graph(graph);
    print("Connected Part :", fmt::join(component_sizes(graph), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
