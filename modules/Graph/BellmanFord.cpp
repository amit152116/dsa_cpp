/*
 * Definition:
 *   Computes shortest distances from a source vertex to all other vertices in a
 * weighted graph. Supports negative edge weights but detects negative cycles.
 *
 * Allowed Operations / Rules:
 *   - Graph can be directed or undirected.
 *   - Edges may have negative weights, but no negative cycles for valid
 * shortest paths.
 *   - Relax all edges |V|-1 times.
 *   - Check for negative cycles in a final pass.
 *
 * Recurrence Relation / Formula:
 *   - dist[v] = min(dist[v], dist[u] + weight(u, v)) for all edges (u, v)
 *
 * Edge Cases / Pitfalls:
 *   - Source vertex distance initialized to 0, others to INT_MAX.
 *   - Negative cycles must be detected to avoid incorrect distances.
 *   - Overflow must be avoided when adding weights to INT_MAX.
 *
 * Complexity:
 *   - Time: O(V * E), V = number of vertices, E = number of edges.
 *   - Space: O(V) for distance array.
 *
 * Use Cases:
 *   - Shortest path calculations in weighted graphs.
 *   - Network routing with potential negative link weights.
 *   - Detecting arbitrage opportunities in finance (negative cycles).
 *
 * Comparison:
 *   - Works with negative weights unlike Dijkstra.
 *   - Slower than Dijkstra (O(VE) vs O(E + V log V)), but handles negative
 * weights.
 *
 * Implementation Notes:
 *   - Relax all edges |V|-1 times to ensure shortest distances.
 *   - |V|-1 more passes mark every vertex affected by a negative cycle.
 *   - Use INT_MAX to represent infinity; set dist[source] = 0.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Fills dist. Returns true if a negative cycle is reachable from source; the
// vertices it affects get the distance INT_MIN.
auto bellman_ford(int n, int source, const vector<WeightedEdge>& edges,
                  vector<int>& dist) -> bool {
    dist.assign(n, INT_MAX);
    dist[source] = 0;

    // Relax edges |V|-1 times
    for (int j = 0; j < n - 1; j++) {
        for (auto [w, u, v] : edges) {
            if (dist[u] != INT_MAX) { dist[v] = min(dist[v], dist[u] + w); }
        }
    }

    // Any edge that still shortens a distance belongs to a negative cycle.
    // Repeat |V|-1 times, so that every vertex behind the cycle is marked too.
    bool cycle = false;
    for (int j = 0; j < n - 1; j++) {
        for (auto [w, u, v] : edges) {
            if (dist[u] == INT_MAX || dist[v] == INT_MIN) { continue; }
            if (dist[u] == INT_MIN || dist[u] + w < dist[v]) {
                cycle = true;
                dist[v] = INT_MIN;
            }
        }
    }
    return cycle;
}

// A vertex is affected if the source reaches it through a negative cycle
auto brute_force(int n, int source, const vector<WeightedEdge>& edges,
                 vector<int>& dist) -> bool {
    vector<Edge> plain;
    for (auto [w, u, v] : edges) {
        plain.emplace_back(u, v);
    }
    auto reach = reachability(directed_graph(n, plain));
    reach[source][source] = true;

    // Cheapest walk from start to every vertex with at most n edges
    auto walk = [&](int start) {
        vector<int> cost(n, INT_MAX);
        cost[start] = 0;
        for (int i = 0; i < n; i++) {
            for (auto [w, u, v] : edges) {
                if (cost[u] != INT_MAX) { cost[v] = min(cost[v], cost[u] + w); }
            }
        }
        return cost;
    };
    dist = walk(source);
    bool cycle = false;
    for (int i = 0; i < n; i++) {
        if (!reach[source][i] || walk(i)[i] >= 0) { continue; }
        cycle = true;
        dist[i] = INT_MIN;
        for (int v = 0; v < n; v++) {
            if (reach[i][v]) { dist[v] = INT_MIN; }
        }
    }
    return cycle;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 6;
        auto edges =
            random_weighted_edges(n, generator() % 12, -3, 10, generator);
        int source = generator() % n;
        vector<int> dist;
        vector<int> expected;
        bool cycle = bellman_ford(n, source, edges, dist);
        bool expected_cycle = brute_force(n, source, edges, expected);
        check_equal(cycle, expected_cycle,
                    fmt::format("negative cycle in random graph {}", i));
        check_equal(dist, expected,
                    fmt::format("distances in random graph {}", i));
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
        {1,  8, 5},
        {-3, 6, 8}
    };
    vector<int> dist;
    if (bellman_ford(9, 1, edges, dist)) { print("Negative Cycle present."); }
    print(fmt::join(dist.begin() + 1, dist.end(), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
