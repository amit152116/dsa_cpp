/*
 * Definition:
 *   Computes shortest paths between all pairs of vertices in a directed graph
 *   using dynamic programming (Floyd-Warshall algorithm).
 *
 * Allowed Operations / Rules:
 *   - Graph must be directed.
 *   - Edge weights can be negative but no negative cycles allowed for correct
 * distances.
 *   - Use DP to iteratively improve distances through intermediate vertices.
 *
 * Recurrence Relation / Formula:
 *   - dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]) for all vertices k
 *
 * Edge Cases / Pitfalls:
 *   - Self-loops with negative weights indicate a negative cycle.
 *   - INF values represent no direct edge.
 *
 * Complexity:
 *   - Time: O(V^3), where V = number of vertices.
 *   - Space: O(V^2) for distance matrix.
 *
 * Example:
 *   Input adjacency matrix:
 *     0   5  INF  10
 *     INF 0   3   INF
 *     INF INF 0    1
 *     INF 2  INF   0
 *   Output distance matrix:
 *     0   5   8   9
 *     INF 0   3   4
 *     INF INF 0   1
 *     INF 2   5   0
 *
 * Use Cases:
 *   - All-pairs shortest path calculations.
 *   - Graphs with small number of vertices (dense or weighted).
 *
 * Comparison:
 *   - Handles negative edge weights unlike Dijkstra.
 *   - Slower than Dijkstra for single-source shortest paths.
 *
 * Implementation Notes:
 *   - Initialize distance matrix with adjacency matrix.
 *   - Iteratively update distances considering each vertex as an intermediate.
 *   - Detect negative cycles by checking dist[i][i] < 0 after updates.
 */

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

enum { INF = 99999 };

// Turns the adjacency matrix into a distance matrix. Returns true if there is a
// negative cycle.
auto floyd_warshall(vector<vector<int>>& dist) -> bool {
    int v = dist.size();

    for (int k = 0; k < v; k++) {
        for (int i = 0; i < v; i++) {
            for (int j = 0; j < v; j++) {
                if (dist[i][k] != INF && dist[k][j] != INF) {
                    dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]);
                }
            }
        }
    }

    // Detect negative cycles
    for (int i = 0; i < v; i++) {
        if (dist[i][i] < 0) { return true; }
    }
    return false;
}

// Bellman-Ford from every vertex: allows one more edge per path in each round
auto brute_force(const vector<vector<int>>& graph,
                 vector<vector<int>>& dist) -> bool {
    int n = graph.size();
    dist.assign(n, vector<int>(n, INF));
    bool cycle = false;
    for (int source = 0; source < n; source++) {
        auto& row = dist[source];
        row[source] = 0;
        for (int round = 1; round <= n; round++) {
            auto next = row;
            for (int u = 0; u < n; u++) {
                for (int v = 0; v < n; v++) {
                    if (row[u] == INF || graph[u][v] == INF) { continue; }
                    next[v] = min(next[v], row[u] + graph[u][v]);
                }
            }
            if (round == n && next != row) { cycle = true; }
            row = next;
        }
    }
    return cycle;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 1 + generator() % 6;
        vector<vector<int>> graph(n, vector<int>(n, INF));
        for (int u = 0; u < n; u++) {
            for (int v = 0; v < n; v++) {
                if (generator() % 2 == 0) {
                    graph[u][v] = static_cast<int>(generator() % 13) - 2;
                }
            }
            graph[u][u] = 0;
        }
        vector<vector<int>> expected;
        bool expected_cycle = brute_force(graph, expected);
        auto dist = graph;
        bool cycle = floyd_warshall(dist);
        check_equal(cycle, expected_cycle,
                    fmt::format("negative cycle in {}", graph));
        if (!expected_cycle) {
            check_equal(dist, expected, fmt::format("distances in {}", graph));
        }
    }
}

void demo() {
    vector<vector<int>> graph = {
        {0,   5,   INF, 10 },
        {INF, 0,   3,   INF},
        {INF, INF, 0,   1  },
        {INF, 2,   INF, 0  }
    };

    if (floyd_warshall(graph)) { print("Negative Cycle present."); }
    for (const auto& row : graph) {
        print(fmt::join(row, " "));
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
