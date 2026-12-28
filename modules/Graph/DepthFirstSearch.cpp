/*
 * Depth-First Search (DFS)
 * -------------------------
 * Definition:
 *   Traverses a graph by exploring as far as possible along each branch
 *   before backtracking.
 *
 * Allowed Operations / Rules:
 *   - Works for directed or undirected graphs.
 *   - Can handle disconnected graphs by iterating over all vertices.
 *
 * Recurrence Relation / Formula:
 *   - Recursive approach: for each node, recursively visit all unvisited
 * neighbors.
 *
 * Edge Cases / Pitfalls:
 *   - Stack overflow for very deep graphs in recursion.
 *   - Ensure visited array is reset for multiple DFS calls.
 *
 * Complexity:
 *   - Time: O(V + E) for adjacency list.
 *   - Space: O(V) for visited array + recursion stack.
 *
 * Comparison:
 *   - DFS vs BFS:
 *       - DFS uses stack/recursion, explores depth first.
 *       - BFS uses queue, explores breadth first.
 *
 * Implementation Notes:
 *   - Uses a recursive helper `dfs_recursion`.
 *   - Iterates all vertices to handle disconnected graphs.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

void dfs_recursion(const Graph& graph, int item, vector<bool>& visited,
                   vector<int>& order) {
    order.push_back(item);
    visited[item] = true;
    for (auto i : graph[item]) {
        if (!visited[i]) { dfs_recursion(graph, i, visited, order); }
    }
}

auto dfs(const Graph& graph) -> vector<int> {
    vector<bool> visited(graph.size());
    vector<int> order;
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i]) { dfs_recursion(graph, i, visited, order); }
    }
    return order;
}

// Iterative version with an explicit stack. Gives the same order.
auto dfs_with_stack(const Graph& graph) -> vector<int> {
    vector<bool> visited(graph.size());
    vector<int> order;
    for (size_t start = 0; start < graph.size(); start++) {
        stack<int> st;
        st.push(start);
        while (!st.empty()) {
            int node = st.top();
            st.pop();
            if (visited[node]) { continue; }
            visited[node] = true;
            order.push_back(node);
            for (auto it = graph[node].rbegin(); it != graph[node].rend();
                 ++it) {
                st.push(*it);
            }
        }
    }
    return order;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        for (const auto& graph :
             {directed_graph(n, edges), undirected_graph(n, edges)}) {
            auto name = fmt::format("{} vertices, {}", n, edges);
            auto order = dfs(graph);
            check_equal(order, dfs_with_stack(graph), "DFS of " + name);

            vector<int> all(n);
            iota(all.begin(), all.end(), 0);
            sort(order.begin(), order.end());
            check_equal(order, all, "nodes in " + name);
        }
    }
    check_equal(dfs(directed_graph(5,
                                   vector<Edge>{
                                       {0, 1},
                                       {0, 2},
                                       {1, 3}
    })),
                vector<int>{0, 1, 3, 2, 4}, "deep before wide");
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
    print("DFS, directed :", fmt::join(dfs(directed), " "));
    print("DFS, undirected :", fmt::join(dfs(undirected_graph(7, edges)), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
