#include "utils/check.hpp"
#include "utils/graph.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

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

/*
 * Topological Sort (DFS-based)
 * -----------------------------
 * Definition:
 *   Orders nodes in a Directed Acyclic Graph (DAG) such that for every edge
 *   u → v, u comes before v in the ordering.
 *
 * Allowed Operations / Rules:
 *   - Only works for DAGs (no cycles allowed).
 *   - Can be implemented using DFS or Kahn’s Algorithm (indegree + queue).
 *
 * Recurrence Relation / Formula:
 *   - Perform DFS, and push nodes to a stack after all neighbors are visited.
 *   - Pop stack to get topological order.
 *
 * Edge Cases / Pitfalls:
 *   - Graph must be acyclic; otherwise, topological order is undefined.
 *   - Ensure all disconnected components are processed.
 *
 * Complexity:
 *   - Time: O(V + E)
 *   - Space: O(V) for visited array + stack.
 *
 * Example:
 *   DAG edges: 5 → 0, 4 → 0, 4 → 1, 2 → 3, 3 → 1
 *   Topological Sort output: 4 5 2 3 1 0 (one possible order)
 *
 * Use Cases:
 *   - Task scheduling.
 *   - Build systems / compilation order.
 *   - Prerequisite ordering in courses.
 *
 * Comparison:
 *   - DFS-based vs Kahn’s Algorithm:
 *       - DFS uses recursion and stack.
 *       - Kahn’s Algorithm uses indegree counting and queue.
 *
 * Implementation Notes:
 *   - Uses a recursive helper `topological_dfs`.
 *   - Stack stores nodes after visiting all neighbors.
 *   - Iterates all vertices to handle disconnected DAG components.
 */
void topological_dfs(const Graph& graph, int node, stack<int>& st,
                     vector<bool>& visited) {
    visited[node] = true;
    for (auto i : graph[node]) {
        if (!visited[i]) { topological_dfs(graph, i, st, visited); }
    }
    st.push(node);
}

auto topological_sort(const Graph& graph) -> vector<int> {
    vector<int> sorted;
    stack<int> st;
    vector<bool> visited(graph.size());
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i]) { topological_dfs(graph, i, st, visited); }
    }
    while (!st.empty()) {
        sorted.push_back(st.top());
        st.pop();
    }
    return sorted;
}

/*
 * Topological Sort using Indegree (Kahn's Algorithm)
 * -------------------------------------------------
 * Definition:
 *   Orders nodes in a Directed Acyclic Graph (DAG) such that for every edge
 *   u → v, u comes before v in the ordering. Uses BFS and indegree counting.
 *
 * Allowed Operations / Rules:
 *   - Only works for DAGs (no cycles allowed).
 *   - Computes indegree for each node and processes nodes with 0 indegree.
 *
 * Recurrence Relation / Formula:
 *   - Initialize indegree for all nodes.
 *   - Push all nodes with indegree 0 into a queue.
 *   - While the queue is not empty:
 *       - Pop node, append to topological order.
 *       - Reduce indegree of all neighbors by 1.
 *       - If neighbor’s indegree becomes 0, enqueue it.
 *
 * Edge Cases / Pitfalls:
 *   - If a cycle exists, not all nodes will be processed (queue becomes empty
 * before all nodes are visited).
 *   - Graph must be directed.
 *
 * Complexity:
 *   - Time: O(V + E) — visiting all nodes and all edges once.
 *   - Space: O(V) — indegree array + queue + output array.
 *
 * Example:
 *   DAG edges: 5 → 0, 4 → 0, 4 → 1, 2 → 3, 3 → 1
 *   Topological Sort output: 4 5 2 3 1 0 (one possible order)
 *
 * Use Cases:
 *   - Task scheduling.
 *   - Course prerequisite ordering.
 *   - Build system dependency resolution.
 *
 * Comparison:
 *   - BFS (Kahn's) vs DFS-based topological sort:
 *       - BFS uses indegree and queue.
 *       - DFS uses recursion and stack.
 *       - BFS can detect cycles naturally by checking if all nodes were
 * processed.
 *
 * Implementation Notes:
 *   - Uses a vector `degree` to track indegrees.
 *   - Uses a queue to process nodes with 0 indegree.
 *   - Appends nodes to `sorted` vector for final topological order.
 */
// If the graph has a cycle, the result does not contain all nodes
auto kahn_sort(const Graph& graph) -> vector<int> {
    vector<int> degree(graph.size());
    for (const auto& neighbors : graph) {
        for (auto ele : neighbors) {
            degree[ele]++;
        }
    }

    queue<int> q;
    for (size_t i = 0; i < degree.size(); i++) {
        if (degree[i] == 0) { q.push(i); }
    }
    vector<int> sorted;
    while (!q.empty()) {
        int node = q.front();
        q.pop();
        sorted.push_back(node);

        for (auto it : graph[node]) {
            degree[it]--;
            if (degree[it] == 0) { q.push(it); }
        }
    }
    return sorted;
}

// -----------------------------    Cycle detection in Graph
// ----------------------------
auto cycle_detect(const Graph& graph, vector<bool>& visited, int node,
                  vector<bool>& stack) -> bool {
    stack[node] = true;

    visited[node] = true;
    for (auto i : graph[node]) {
        if (stack[i]) { return true; }
        if (!visited[i] && cycle_detect(graph, visited, i, stack)) {
            return true;
        }
    }

    stack[node] = false;
    return false;
}

auto has_cycle(const Graph& graph) -> bool {
    vector<bool> visited(graph.size());
    vector<bool> stack(graph.size());
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && cycle_detect(graph, visited, i, stack)) {
            return true;
        }
    }
    return false;
}

// ----------------------------------------   Eulerian Path
// ---------------------------------------
void eulerian_path() {}

// ---------------------------------------   Eulerian Circuit
// --------------------------------------
void eulerian_circuit() {}

// Iterative depth-first search, as a reference for the recursive one
auto dfs_with_stack(const Graph& graph,
                    const vector<int>& starts) -> vector<int> {
    vector<bool> visited(graph.size());
    vector<int> order;
    for (int start : starts) {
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

// True if order contains every node once and all edges point forward
auto is_topological(const Graph& graph, const vector<int>& order) -> bool {
    vector<int> position(graph.size(), -1);
    for (size_t i = 0; i < order.size(); i++) {
        position[order[i]] = i;
    }
    if (order.size() != graph.size()) { return false; }
    for (size_t u = 0; u < graph.size(); u++) {
        if (position[u] == -1) { return false; }
        for (int v : graph[u]) {
            if (position[u] >= position[v]) { return false; }
        }
    }
    return true;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        auto edges = random_edges(n, generator() % 12, generator);
        Graph graph = directed_graph(n, edges);
        auto name = fmt::format("{} vertices, {}", n, edges);

        vector<int> all(n);
        iota(all.begin(), all.end(), 0);
        check_equal(dfs(graph), dfs_with_stack(graph, all), "DFS of " + name);
        auto order = bfs(graph);
        sort(order.begin(), order.end());
        check_equal(order, all, "nodes in BFS of " + name);

        auto reach = reachability(graph);
        bool cycle = false;
        for (int node = 0; node < n; node++) {
            cycle = cycle || reach[node][node];
        }
        check_equal(has_cycle(graph), cycle, "cycle in " + name);
        check_equal(is_topological(graph, kahn_sort(graph)), !cycle,
                    "Kahn's algorithm for " + name);
        if (!cycle) {
            check_equal(is_topological(graph, topological_sort(graph)), true,
                        "topological sort of " + name);
        }
    }
}

void show(const Graph& graph) {
    print_graph(graph);
    print("BFS :", fmt::join(bfs(graph), " "));
    print("DFS :", fmt::join(dfs(graph), " "));
    print("Topological Sort (DFS) :", fmt::join(topological_sort(graph), " "));
    print("Topological Sort (Kahn) :", fmt::join(kahn_sort(graph), " "));
    print(has_cycle(graph) ? "Cycle Detected" : "No Cycle Detected");
}

auto main() -> int {
    vector<Edge> edges1 = {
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
    print("Graph 1 :");
    show(directed_graph(7, edges1));

    vector<Edge> edges2 = {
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
    print("\nGraph 2 :");
    show(directed_graph(13, edges2));

    self_check();
    return check_result();
}
