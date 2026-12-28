/*
 * Definition:
 *   Finds the Minimum Spanning Tree (MST) of a connected, weighted, undirected
 * graph using Kruskal's algorithm.
 *
 * Allowed Operations / Rules:
 *   - Graph must be undirected and connected.
 *   - Edge weights can be positive or zero.
 *   - Use Disjoint Set (Union-Find) to detect cycles.
 *   - Add edges in ascending order of weight, ignoring edges that form a cycle.
 *
 * Recurrence Relation / Formula:
 *   - Sort edges by weight.
 *   - For each edge (u,v) in sorted order:
 *       if find_set(u) != find_set(v):
 *           union_sets(u,v) and add edge to MST
 *
 * Edge Cases / Pitfalls:
 *   - Graph must be connected; otherwise, MST does not exist.
 *   - Duplicate edges or self-loops must be handled carefully.
 *
 * Complexity:
 *   - Time: O(E log V) due to sorting and union-find operations.
 *   - Space: O(V + E) for storing edges and disjoint set.
 *
 * Use Cases:
 *   - Network design (laying cables with minimal cost).
 *   - Clustering algorithms.
 *   - Any system requiring minimal connectivity cost.
 *
 * Comparison:
 *   - Kruskal vs Prim:
 *       - Kruskal works better for sparse graphs.
 *       - Prim is more efficient for dense graphs.
 *
 * Implementation Notes:
 *   - Use Disjoint Set (Union-Find) with path compression for cycle detection.
 *   - Sort edges by weight before processing.
 */

#include "../DataStructures/DisjointSet.hpp"
#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Returns the MST edges, or a spanning forest if the graph is not connected
auto kruskal_mst(vector<WeightedEdge> edges) -> vector<WeightedEdge> {
    DisjointSet set;
    vector<WeightedEdge> mst;

    // Sort edges by weight
    sort(edges.begin(), edges.end());

    // Process edges
    for (const auto& edge : edges) {
        if (set.find_set(edge.u) != set.find_set(edge.v)) {  // If no cycle
            set.union_sets(edge.u, edge.v);
            mst.push_back(edge);
        }
    }

    return mst;
}

auto total_weight(const vector<WeightedEdge>& edges) -> int {
    int total = 0;
    for (const auto& edge : edges) {
        total += edge.weight;
    }
    return total;
}

// Tries every subset of edges and keeps the cheapest one that connects as many
// vertices as all edges together
auto brute_force(int n, const vector<WeightedEdge>& edges) -> int {
    auto count_components = [&](unsigned subset) {
        vector<int> label(n);
        iota(label.begin(), label.end(), 0);
        int components = n;
        for (size_t i = 0; i < edges.size(); i++) {
            int from = label[edges[i].u];
            int to = label[edges[i].v];
            if ((subset >> i & 1) == 0 || from == to) { continue; }
            replace(label.begin(), label.end(), from, to);
            components--;
        }
        return components;
    };
    unsigned all = (1U << edges.size()) - 1;
    int components = count_components(all);
    int best = INT_MAX;
    for (unsigned subset = 0; subset <= all; subset++) {
        if (count_components(subset) != components) { continue; }
        int cost = 0;
        for (size_t i = 0; i < edges.size(); i++) {
            if ((subset >> i & 1) != 0) { cost += edges[i].weight; }
        }
        best = min(best, cost);
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 200; i++) {
        int n = 2 + generator() % 5;
        auto edges =
            random_weighted_edges(n, generator() % 9, 0, 10, generator);
        check_equal(total_weight(kruskal_mst(edges)), brute_force(n, edges),
                    fmt::format("MST cost of random graph {}", i));
    }
}

void demo() {
    // {weight, vertex1, vertex2}
    vector<WeightedEdge> edges = {
        {5,  1, 2},
        {6,  2, 3},
        {2,  4, 3},
        {9,  1, 4},
        {5,  3, 5},
        {10, 5, 6},
        {7,  6, 7},
        {1,  7, 8},
        {1,  8, 5}
    };
    auto mst = kruskal_mst(edges);
    for (auto [w, u, v] : mst) {
        print(u, v);
    }
    print("Cost of MST:", total_weight(mst));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
