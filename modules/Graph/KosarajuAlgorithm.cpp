/*
 * Definition:
 *   Finds strongly connected components (SCCs) in a directed graph
 *   using Kosaraju's algorithm.
 *
 * Allowed Operations / Rules:
 *   - Works only on directed graphs.
 *   - Uses two DFS traversals:
 *       1. First DFS on original graph to compute finishing times.
 *       2. Second DFS on reversed graph in finishing-time order.
 *
 * Recurrence Relation / Formula:
 *   - DFS recursively visits unvisited neighbors.
 *   - Nodes reachable in the second DFS form a strongly connected component.
 *
 * Edge Cases / Pitfalls:
 *   - Graph must be directed; SCC is meaningless for undirected graphs.
 *   - Disconnected graphs are handled naturally.
 *
 * Complexity:
 *   - Time: O(V + E)
 *   - Space: O(V + E) for adjacency lists and visited arrays
 *
 * Use Cases:
 *   - Detecting cycles and strongly connected regions in graphs.
 *   - Compiler optimizations (finding cyclic dependencies).
 *   - Analyzing web link structures or social networks.
 *
 * Comparison:
 *   - Faster and simpler than Tarjan for explicit two-pass DFS.
 *   - Tarjan uses single DFS and maintains low-link values.
 *
 * Implementation Notes:
 *   - Uses a stack to store finishing times of the first DFS.
 *   - Reverses the graph for the second DFS.
 *   - Each DFS traversal marks nodes as visited to avoid reprocessing.
 */

#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// First DFS to compute finishing times
void dfs(const Graph& graph, vector<bool>& visit, stack<int>& st, int node) {
    visit[node] = true;
    for (auto neighbor : graph[node]) {
        if (!visit[neighbor]) { dfs(graph, visit, st, neighbor); }
    }
    st.push(node);
}

// DFS on reversed graph to find SCCs
void kosaraju(const Graph& reverse_graph, int node, vector<bool>& visit) {
    visit[node] = true;
    for (auto neighbor : reverse_graph[node]) {
        if (!visit[neighbor]) { kosaraju(reverse_graph, neighbor, visit); }
    }
}

auto count_scc(const Graph& graph) -> int {
    int n = graph.size();
    Graph reverse_graph(n);
    for (int u = 0; u < n; u++) {
        for (int v : graph[u]) {
            reverse_graph[v].insert(u);
        }
    }

    vector<bool> visit(n, false);
    stack<int> st;
    int count = 0;

    // First DFS on original graph
    for (int i = 0; i < n; i++) {
        if (!visit[i]) { dfs(graph, visit, st, i); }
    }

    // Second DFS on reversed graph
    visit.assign(n, false);
    while (!st.empty()) {
        int node = st.top();
        st.pop();
        if (!visit[node]) {
            count++;
            kosaraju(reverse_graph, node, visit);
        }
    }

    return count;
}

// Two vertices are in the same component if each can reach the other
auto brute_force(const Graph& graph) -> int {
    auto reach = reachability(graph);
    int n = graph.size();
    int count = 0;
    for (int i = 0; i < n; i++) {
        bool first_of_component = true;
        for (int j = 0; j < i; j++) {
            if (reach[i][j] && reach[j][i]) { first_of_component = false; }
        }
        if (first_of_component) { count++; }
    }
    return count;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 15, generator);
        Graph graph = directed_graph(n, edges);
        check_equal(count_scc(graph), brute_force(graph),
                    fmt::format("components of {} vertices, {}", n, edges));
    }
}

void demo() {
    vector<Edge> edges = {
        {0, 1},
        {1, 2},
        {2, 0},
        {3, 0},
        {3, 2},
        {3, 4},
        {4, 5},
        {5, 0},
        {5, 3},
        {6, 4},
        {6, 7},
        {7, 5},
        {7, 6}
    };
    print("No of Strongly Connected Components (SCC) :",
          count_scc(directed_graph(8, edges)));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
