/*
 * Breadth-First Search (BFS)
 * ---------------------------
 * Definition:
 *   Traverses a graph level by level, visiting all nodes at the current depth
 *   before moving to the next level.
 *
 * Allowed Operations / Rules:
 *   - Works for directed or undirected graphs.
 *   - Can handle disconnected graphs by iterating over all vertices.
 *
 * Recurrence Relation / Formula:
 *   - Uses a queue to process nodes in FIFO order.
 *   - For each node, enqueue all unvisited neighbors.
 *
 * Edge Cases / Pitfalls:
 *   - Ensure all nodes are visited in disconnected graphs.
 *   - Avoid revisiting nodes to prevent infinite loops.
 *
 * Complexity:
 *   - Time: O(V + E) for adjacency list.
 *   - Space: O(V) for visited array and queue.
 *
 * Implementation Notes:
 *   - Uses `queue` to maintain the current frontier.
 *   - Iterates through all vertices to handle disconnected components.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto bfs(const Graph& graph) -> vector<int> {
    vector<int> order;
    vector<bool> visited(graph.size());
    queue<int> st;
    for (size_t item = 0; item < graph.size(); item++) {
        if (!visited[item]) {
            st.push(item);
            visited[item] = true;

            while (!st.empty()) {
                int i = st.front();
                st.pop();
                order.push_back(i);
                for (auto j : graph[i]) {
                    if (!visited[j]) {
                        visited[j] = true;
                        st.push(j);
                    }
                }
            }
        }
    }
    return order;
}

// Distance of every node from start by relaxing all edges, or -1
auto brute_force_levels(const Graph& graph, int start) -> vector<int> {
    vector<int> level(graph.size(), -1);
    level[start] = 0;
    for (size_t round = 0; round < graph.size(); round++) {
        for (size_t u = 0; u < graph.size(); u++) {
            for (int v : graph[u]) {
                if (level[u] == -1) { continue; }
                if (level[v] == -1 || level[v] > level[u] + 1) {
                    level[v] = level[u] + 1;
                }
            }
        }
    }
    return level;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        for (const auto& graph :
             {directed_graph(n, edges), undirected_graph(n, edges)}) {
            auto name = fmt::format("{} vertices, {}", n, edges);
            auto order = bfs(graph);

            // Nodes that can be reached from 0 come first, level by level
            auto level = brute_force_levels(graph, 0);
            size_t reachable = n - count(level.begin(), level.end(), -1);
            for (size_t j = 0; j < order.size(); j++) {
                check_equal(level[order[j]] != -1, j < reachable,
                            "reachable nodes first in " + name);
                if (j > 0 && j < reachable) {
                    check_equal(level[order[j - 1]] <= level[order[j]], true,
                                "levels in " + name);
                }
            }

            vector<int> all(n);
            iota(all.begin(), all.end(), 0);
            sort(order.begin(), order.end());
            check_equal(order, all, "nodes in " + name);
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
    Graph directed = directed_graph(7, edges);
    print_graph(directed);
    print("BFS, directed :", fmt::join(bfs(directed), " "));
    print("BFS, undirected :", fmt::join(bfs(undirected_graph(7, edges)), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
