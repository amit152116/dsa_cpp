/*
 * Definition:
 *   Computes the shortest distances from a source vertex to all other vertices
 *   in a weighted graph with non-negative edge weights using Dijkstra's
 * algorithm.
 *
 * Allowed Operations / Rules:
 *   - Graph can be directed or undirected.
 *   - Edge weights must be non-negative.
 *   - Use priority queue (or set) to always expand the node with minimum
 *      tentative distance.
 *
 * Recurrence Relation / Formula:
 *   - dist[v] = min(dist[v], dist[u] + weight(u, v)) for all adjacent nodes u
 *
 * Edge Cases / Pitfalls:
 *   - Negative edge weights break the algorithm; use Bellman-Ford for those
 *      cases.
 *   - Dense graphs can make the set-based implementation slow (O(V^2 log V)).
 *   - Always remove previous entries from the set before updating distances.
 *
 * Complexity:
 *   - Time: O((V + E) log V) using set or priority queue
 *   - Space: O(V + E) for adjacency representation, O(V) for distance array and
 *      set
 *
 * Use Cases:
 *   - GPS navigation and routing.
 *   - Network packet routing.
 *   - Resource optimization problems on graphs with non-negative weights.
 *
 * Comparison:
 *   - Faster than Bellman-Ford for graphs without negative edges.
 *   - Cannot handle negative edge weights unlike Bellman-Ford.
 *   - Slower than Floyd-Warshall for dense graphs if V is small and E ~ V^2.
 *
 * Implementation Notes:
 *   - Uses a `set` to act as a priority queue for node selection.
 *   - Update distance and re-insert node into the set if a shorter path is
 *      found.
 *   - Maintain distance array initialized to INT_MAX, source = 0.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto dijkstra(const WeightedGraph& graph, int source,
              int& count) -> vector<int> {
    vector<int> dist(graph.size(), INT_MAX);
    dist[source] = 0;
    set<pair<int, int>> st;  // {distance, vertex}
    st.insert({0, source});

    while (!st.empty()) {
        auto x = *st.begin();
        int node = x.second;
        st.erase(x);

        for (auto i : graph[node]) {
            int child = i.first;
            int weight = i.second;
            count++;

            if (dist[child] > dist[node] + weight) {
                if (dist[child] != INT_MAX) { st.erase({dist[child], child}); }
                dist[child] = dist[node] + weight;
                st.insert({dist[child], child});
            }
        }
    }

    return dist;
}

// Relaxes every edge n times, without a priority queue
auto brute_force(int n, int source,
                 const vector<WeightedEdge>& edges) -> vector<int> {
    vector<int> dist(n, INT_MAX);
    dist[source] = 0;
    for (int i = 0; i < n; i++) {
        for (auto [w, u, v] : edges) {
            if (dist[u] != INT_MAX) { dist[v] = min(dist[v], dist[u] + w); }
        }
    }
    return dist;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 8;
        auto edges =
            random_weighted_edges(n, generator() % 20, 0, 10, generator);
        int source = generator() % n;
        int count = 0;
        check_equal(dijkstra(directed_graph(n, edges), source, count),
                    brute_force(n, source, edges),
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
    int count = 0;
    vector<int> dist = dijkstra(directed_graph(9, edges), 1, count);
    print(count);
    print(fmt::join(dist.begin() + 1, dist.end(), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
