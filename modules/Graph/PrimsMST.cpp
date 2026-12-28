/*
 * Definition:
 *   Computes the Minimum Spanning Tree (MST) of a connected, weighted,
 * undirected graph using Prim's algorithm.
 *
 * Allowed Operations / Rules:
 *   - Graph must be undirected and connected.
 *   - Edge weights can be positive or zero.
 *   - Select edges incrementally, always choosing the minimum-weight edge
 *      connecting a visited node to an unvisited node.
 *
 * Recurrence Relation / Formula:
 *   - Start from a source vertex.
 *   - While there are unvisited vertices:
 *       - Select edge (u,v) with minimum weight where u is visited and v is
 *          unvisited.
 *       - Add v to MST and update distances for adjacent unvisited vertices.
 *
 * Edge Cases / Pitfalls:
 *   - Graph must be connected; otherwise, MST does not exist.
 *   - Multiple edges between same vertices are allowed; only the smallest
 *      weight counts.
 *   - Avoid revisiting nodes by marking them visited.
 *
 * Complexity:
 *   - Time: O(E log V) using a set or priority queue.
 *           O(V^2) if using adjacency matrix without a heap, good for dense
 *          graphs.
 *   - Space: O(V + E) for adjacency list and auxiliary arrays.
 *
 * Use Cases:
 *   - Network design (minimum cost connectivity, like laying cables).
 *   - Designing efficient pipelines, power grids, and transport networks.
 *   - Clustering algorithms in machine learning.
 *
 * Comparison:
 *   - Prim vs Kruskal:
 *       - Prim is efficient for dense graphs (especially with adjacency
 *          matrix).
 *       - Kruskal works better for sparse graphs.
 *
 * Implementation Notes:
 *   - Uses a set to maintain the minimum edge efficiently (like a priority
 *      queue).
 *   - Maintains `dist` array for minimum edge weight to MST and `parent` array
 *      for MST edges.
 *   - Iteratively adds the vertex with minimum connecting edge to the MST.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Returns the MST edges of the component that contains source
auto prims_mst(const WeightedGraph& graph, int source) -> vector<WeightedEdge> {
    int n = graph.size();
    vector<WeightedEdge> mst;

    vector<int> dist(n, INT_MAX);
    vector<bool> visit(n, false);
    vector<int> parent(n, -1);

    set<pair<int, int>> st;
    st.insert({0, source});
    dist[source] = 0;
    while (!st.empty()) {
        auto x = *st.begin();
        int u = x.second;
        int w = x.first;
        visit[u] = true;
        if (u != source) { mst.push_back({w, parent[u], u}); }
        st.erase(x);
        for (auto i : graph[u]) {
            int child = i.first;
            int weight = i.second;
            if (visit[child]) { continue; }
            if (dist[child] > weight) {
                st.erase({dist[child], child});
                dist[child] = weight;
                st.insert({dist[child], child});
                parent[child] = u;
            }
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

// Adds the cheapest edge that leaves the tree until there is none
auto brute_force(int n, int source, const vector<WeightedEdge>& edges) -> int {
    vector<bool> in_tree(n);
    in_tree[source] = true;
    int cost = 0;
    while (true) {
        const WeightedEdge* p_best = nullptr;
        for (const auto& edge : edges) {
            if (in_tree[edge.u] != in_tree[edge.v] &&
                (p_best == nullptr || edge.weight < p_best->weight)) {
                p_best = &edge;
            }
        }
        if (p_best == nullptr) { return cost; }
        in_tree[p_best->u] = in_tree[p_best->v] = true;
        cost += p_best->weight;
    }
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 8;
        auto edges =
            random_weighted_edges(n, generator() % 20, 0, 10, generator);
        int source = generator() % n;
        check_equal(total_weight(prims_mst(undirected_graph(n, edges), source)),
                    brute_force(n, source, edges),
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
    auto mst = prims_mst(undirected_graph(9, edges), 1);
    for (auto [w, u, v] : mst) {
        print(u, v);
    }
    print("Cost of MST :", total_weight(mst));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
