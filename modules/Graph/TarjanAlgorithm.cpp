#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;
map<int, set<int>> g_graph;

/*
 * Definition:
 *   Finds all Strongly Connected Components (SCCs) in a directed graph using
 * Tarjan's algorithm.
 *
 * Allowed Operations / Rules:
 *   - Graph is directed.
 *   - Traverse nodes using DFS.
 *   - Maintain a stack to track nodes in the current DFS path.
 *   - Each node gets a discovery time: its position in the DFS visit order.
 *   - Each node has a low-link value: the smallest discovery time reachable
 *      from its DFS subtree through nodes still on the stack.
 *
 * Recurrence Relation / Formula:
 *   - low_link[node] = min of:
 *       - disc[node]
 *       - low_link[child] for each DFS tree child
 *       - disc[neighbor] for each visited neighbor still on the stack
 *   - A node is the root of an SCC if low_link[node] == disc[node].
 *
 * Edge Cases / Pitfalls:
 *   - Multiple edges between nodes.
 *   - Disconnected graph components.
 *   - Correctly marking nodes as not on stack after popping SCC.
 *   - Comparing node numbers instead of discovery times splits SCCs whenever
 *      the DFS does not visit nodes in numeric order.
 *
 * Complexity:
 *   - Time: O(V + E) where V = number of vertices, E = number of edges.
 *   - Space: O(V) for stack, low_link and discovery time arrays.
 *
 * Use Cases:
 *   - Detect cycles in directed graphs.
 *   - Identify independent modules in software dependency graphs.
 *   - Analyze strongly connected components in networks or social graphs.
 *
 * Comparison:
 *   - Faster than Kosaraju’s algorithm in practice because it uses a single DFS
 *      pass.
 *   - DFS-based, unlike BFS algorithms which cannot compute SCC directly.
 *
 * Implementation Notes:
 *   - DFS recursively visits unvisited nodes.
 *   - Use stack to keep track of nodes in the current DFS path.
 *   - Update low-link values based on children and nodes in the stack.
 *   - Increment SCC count when a root node of an SCC is found
 *   (low_link[node] == disc[node]).
 */
// disc[node] is -1 until the node is visited
void tarjan(vector<int>& disc, vector<int>& low_link, stack<int>& st,
            vector<bool>& on_stack, int node, int& timer, int& count) {
    st.push(node);
    disc[node] = low_link[node] = timer++;
    on_stack[node] = true;
    for (auto i : g_graph[node]) {
        if (disc[i] == -1) {
            tarjan(disc, low_link, st, on_stack, i, timer, count);
            low_link[node] = min(low_link[node], low_link[i]);
        } else if (on_stack[i]) {
            low_link[node] = min(low_link[node], disc[i]);
        }
    }

    if (low_link[node] == disc[node]) {
        while (!st.empty()) {
            int curr = st.top();
            st.pop();
            on_stack[curr] = false;
            if (curr == node) { break; }
        }
        count++;
    }
}

auto main() -> int {
    vector<vector<int>> edges = {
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

    int n = 8;
    for (auto i : edges) {
        int u = i[0];
        int v = i[1];

        g_graph[u].insert(v);
    }
    vector<int> disc(n, -1);
    vector<int> low_link(n);
    stack<int> st;
    vector<bool> on_stack(n);
    int timer = 0;
    int count = 0;
    for (int i = 0; i < n; i++) {
        if (disc[i] == -1) {
            tarjan(disc, low_link, st, on_stack, i, timer, count);
        }
    }
    print("No of Strongly Connected Components (SCC) :", count);
    return 0;
}
