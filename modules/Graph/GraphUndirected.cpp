#include "../Data Structure/DisjointSet.hpp"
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
// Visits the nodes that can be reached from item
auto bfs(const Graph& graph, int item = 0) -> vector<int> {
    vector<int> order;
    vector<bool> visited(graph.size());
    queue<int> st;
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
void dfs(const Graph& graph, vector<bool>& visited, vector<int>& order,
         int item = 0) {
    order.push_back(item);
    visited[item] = true;
    for (auto i : graph[item]) {
        if (!visited[i]) { dfs(graph, visited, order, i); }
    }
}

// -----------------------------    DFS in Graph    ----------------------------
/* When to use DFS in graph?
    1. No. of Connected Components
    2. Compute Minimum Spanning Tree of graph
    3. Detect and find cycles in graph
    4. Checking if graph is Bipartite
    5. Find Strongly Connected Components
    6. Topological sort of graph
    7. Find bridge and articulation point
    8. Find argumenting path in network flow
    9. Generate Mazes
*/

// -----------    Cycle detection in Graph -----------------
auto cycle_detect(const Graph& graph, vector<bool>& visited, int node,
                  int parent) -> bool {
    visited[node] = true;
    for (auto i : graph[node]) {
        if (i != parent) {
            if (visited[i]) { return true; }
            if (cycle_detect(graph, visited, i, node)) { return true; }
        }
    }
    return false;
}

auto has_cycle(const Graph& graph) -> bool {
    vector<bool> visited(graph.size());
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && cycle_detect(graph, visited, i, -1)) { return true; }
    }
    return false;
}

// Cycle detection using disjoint sets. Every edge must be listed once.
auto has_cycle_disjoint_set(const vector<Edge>& edges) -> bool {
    DisjointSet disjoint_set;
    for (auto [u, v] : edges) {
        if (disjoint_set.find_set(u) == disjoint_set.find_set(v)) {
            return true;
        }
        disjoint_set.union_sets(u, v);
    }
    return false;
}

// -----------------------------    Connected Graph ----------------------------
auto connected_graph(const Graph& graph, vector<bool>& visited,
                     int node) -> int {
    int x = 1;
    visited[node] = true;
    for (auto i : graph[node]) {
        if (!visited[i]) { x += connected_graph(graph, visited, i); }
    }
    return x;
}

auto component_sizes(const Graph& graph) -> vector<int> {
    vector<bool> visited(graph.size());
    vector<int> sizes;
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i]) {
            sizes.push_back(connected_graph(graph, visited, i));
        }
    }
    return sizes;
}

// ----------------    Bipartite Graph by DFS ------------------------

auto is_bipartite_graph(const Graph& graph, vector<bool>& visited, int node,
                        vector<int>& set, int color) -> bool {
    if (set[node] != -1 and set[node] != color) { return false; }
    set[node] = color;
    if (visited[node]) { return true; }
    visited[node] = true;
    for (auto i : graph[node]) {
        if (!is_bipartite_graph(graph, visited, i, set, color ^ 1)) {
            return false;
        }
    }
    return true;
}

// Fills colors with 0 and 1. They are incomplete if the result is false.
auto is_bipartite(const Graph& graph, vector<int>& colors) -> bool {
    vector<bool> visited(graph.size());
    colors.assign(graph.size(), -1);
    for (size_t i = 0; i < graph.size(); i++) {
        if (!visited[i] && !is_bipartite_graph(graph, visited, i, colors, 0)) {
            return false;
        }
    }
    return true;
}

// -----------------------------   Eulerian Path    ----------------------------
void eulerian_path() {}

// ------------------------- Eulerian Circuit ----------------------------
void eulerian_circuit() {}

// -----------------------------   Adjancey Matrix ----------------------------
auto adjacency_matrix(int n, const vector<Edge>& edges) -> vector<vector<int>> {
    vector<vector<int>> matrix(n, vector<int>(n, 0));
    for (auto [x, y] : edges) {
        matrix[x][y] = 1;
        matrix[y][x] = 1;
    }
    return matrix;
}

// -----------------------------  Finding Center of Rooted Tree
// ----------------------
auto find_center(const Graph& /*graph*/) -> vector<int> {
    vector<int> center;
    return center;
}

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

// Tries every way to split the vertices into two groups
auto brute_force_bipartite(int n, const vector<Edge>& edges) -> bool {
    for (int groups = 0; groups < 1 << n; groups++) {
        bool valid = true;
        for (auto [u, v] : edges) {
            if ((groups >> u & 1) == (groups >> v & 1)) { valid = false; }
        }
        if (valid) { return true; }
    }
    return false;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 2 + generator() % 7;
        Graph graph =
            undirected_graph(n, random_edges(n, generator() % 10, generator));
        vector<Edge> edges;  // every edge once
        for (int u = 0; u < n; u++) {
            for (int v : graph[u]) {
                if (u < v) { edges.emplace_back(u, v); }
            }
        }
        auto name = fmt::format("{} vertices, {}", n, edges);

        auto matrix = adjacency_matrix(n, edges);
        auto reach = reachability(graph);
        vector<int> sizes;
        for (int u = 0; u < n; u++) {
            int size = 1;
            bool first = true;
            for (int v = 0; v < n; v++) {
                check_equal(matrix[u][v] == 1, graph[u].contains(v),
                            "adjacency matrix of " + name);
                if (u == v || !reach[u][v]) { continue; }
                size++;
                if (v < u) { first = false; }
            }
            if (first) { sizes.push_back(size); }
        }
        check_equal(component_sizes(graph), sizes, "components of " + name);

        // A graph without cycles has n - components edges
        bool cycle = edges.size() + sizes.size() > static_cast<size_t>(n);
        check_equal(has_cycle(graph), cycle, "cycle in " + name);
        check_equal(has_cycle_disjoint_set(edges), cycle,
                    "cycle (disjoint set) in " + name);

        vector<int> colors;
        bool bipartite = is_bipartite(graph, colors);
        check_equal(bipartite, brute_force_bipartite(n, edges),
                    "bipartite: " + name);
        for (auto [u, v] : edges) {
            if (bipartite) {
                check_equal(colors[u] + colors[v], 1, "colors of " + name);
            }
        }

        vector<bool> visited(n);
        vector<int> dfs_order;
        dfs(graph, visited, dfs_order);
        check_equal(dfs_order, dfs_with_stack(graph, {0}), "DFS of " + name);
        auto bfs_order = bfs(graph);
        sort(bfs_order.begin(), bfs_order.end());
        sort(dfs_order.begin(), dfs_order.end());
        check_equal(bfs_order, dfs_order, "nodes in BFS of " + name);
    }
}

void show(const Graph& graph) {
    print_graph(graph);
    print("BFS :", fmt::join(bfs(graph), " "));
    vector<bool> visited(graph.size());
    vector<int> order;
    dfs(graph, visited, order);
    print("DFS :", fmt::join(order, " "));
    print(has_cycle(graph) ? "Cycle Detected" : "No Cycle Detected");
    print("Connected Part :", fmt::join(component_sizes(graph), " "));
    vector<int> colors;
    if (is_bipartite(graph, colors)) {
        print("Color of Graph :", fmt::join(colors, " "));
    } else {
        print("Not Bipartite Graph");
    }
}

auto main() -> int {
    vector<Edge> edges1 = {
        {0, 1},
        {0, 6},
        {1, 2},
        {1, 4},
        {2, 6},
        {3, 2},
        {5, 3},
        {4, 3}
    };
    print("Graph 1 :");
    show(undirected_graph(7, edges1));
    print("Adjacency matrix :");
    for (const auto& row : adjacency_matrix(7, edges1)) {
        print(fmt::join(row, " "));
    }
    print("Cycle (disjoint set) :", has_cycle_disjoint_set(edges1));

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
    show(undirected_graph(13, edges2));

    vector<Edge> edges3 = {
        {2,  0 },
        {1,  3 },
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
    print("\nGraph 3 :");
    show(undirected_graph(13, edges3));

    self_check();
    return check_result();
}
