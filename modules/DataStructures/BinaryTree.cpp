// Binary tree: traversals, views, diameter, lowest common ancestor and more.
// Idea: solve both subtrees recursively, then combine the results.
// Time: O(n) per operation, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/pool.hpp"
#include "utils/tree.hpp"

#include <bits/stdc++.h>
using namespace std;

class Node {
  public:

    int val;
    Node* left{nullptr};
    Node* right{nullptr};

    explicit Node(int val) : val(val) {}
};

// ------------------------------------     Inorder Traversal
// ---------------------------------------
void in_order_traversal(Node* p_root, vector<int>& arr) {
    stack<Node*> st;
    while (!st.empty() || p_root) {
        while (p_root) {
            st.push(p_root);
            p_root = p_root->left;
        }
        p_root = st.top();
        st.pop();
        arr.push_back(p_root->val);
        p_root = p_root->right;
    }
}

// ------------------------------------     Preorder Traversal
// ---------------------------------------
void pre_order_traversal(Node* p_root, vector<int>& arr) {
    stack<Node*> st;
    while (!st.empty() || p_root) {
        while (p_root) {
            if (p_root->right) { st.push(p_root->right); }
            arr.push_back(p_root->val);
            p_root = p_root->left;
        }
        if (!st.empty()) {
            p_root = st.top();
            st.pop();
        }
    }
}

// ------------------------------------     Postorder Traversal
// ---------------------------------------
void post_order_traversal(Node* p_root, vector<int>& arr) {
    if (p_root == nullptr) { return; }
    post_order_traversal(p_root->left, arr);
    post_order_traversal(p_root->right, arr);
    arr.push_back(p_root->val);
}

// ------------------------------------     Level Order Traversal / BFS
// ---------------------------------------
// Returns the number of levels
auto level_order_traversal(Node* p_root, vector<int>& arr) -> int {
    if (!p_root) { return 0; }
    queue<Node*> st;
    st.push(p_root);
    int level = 0;
    while (!st.empty()) {
        int n = st.size();
        for (int i = 0; i < n; i++) {
            p_root = st.front();
            st.pop();
            arr.push_back(p_root->val);
            if (p_root->left) { st.push(p_root->left); }
            if (p_root->right) { st.push(p_root->right); }
        }
        level++;
    }
    return level;
}

// -----------------------------    Build Tree using Inorder and Preorder
// ----------------------------
auto search(const vector<int>& inorder, int start, int end, int key) -> int {
    for (int i = start; i <= end; i++) {
        if (inorder[i] == key) { return i; }
    }
    return -1;
}

// idx is the index of the next root in preorder, start with 0
auto build_tree_pre_order(Pool<Node>& pool, const vector<int>& preorder,
                          const vector<int>& inorder, int start, int end,
                          int& idx) -> Node* {
    if (start > end) { return nullptr; }
    int curr = preorder[idx];
    idx++;
    Node* node = pool.make(curr);
    int pos = search(inorder, start, end, curr);
    node->left =
        build_tree_pre_order(pool, preorder, inorder, start, pos - 1, idx);
    node->right =
        build_tree_pre_order(pool, preorder, inorder, pos + 1, end, idx);
    return node;
}

// -----------------------------    Build Tree using Inorder and Postorder
// ----------------------------
// idx is the index of the next root in postorder, start with the last one
auto build_tree_post_order(Pool<Node>& pool, const vector<int>& postorder,
                           const vector<int>& inorder, int start, int end,
                           int& idx) -> Node* {
    if (start > end) { return nullptr; }
    int curr = postorder[idx];
    idx--;
    Node* node = pool.make(curr);
    int pos = search(inorder, start, end, curr);

    node->right =
        build_tree_post_order(pool, postorder, inorder, pos + 1, end, idx);
    node->left =
        build_tree_post_order(pool, postorder, inorder, start, pos - 1, idx);
    return node;
}

// -----------------------------    NO. of Nodes of Tree
// ----------------------------
auto count_nodes(Node* p_root) -> int {
    if (!p_root) { return 0; }
    return 1 + count_nodes(p_root->left) + count_nodes(p_root->right);
}

// -----------------------------    Sum of Nodes of Tree
// ----------------------------
auto sum_nodes(Node* p_root) -> int {
    if (!p_root) { return 0; }
    return p_root->val + sum_nodes(p_root->left) + sum_nodes(p_root->right);
}

// -----------------------------    Height of Binary Tree
// ----------------------------
auto tree_height(Node* p_root) -> int {
    if (!p_root) { return 0; }
    int left = tree_height(p_root->left);
    int right = tree_height(p_root->right);
    return max(left, right) + 1;
}

// -----------------------------    Diameter of Binary Tree - 1
// ---------------------------- Time complexity = O(n^2)
auto tree_diameter(Node* p_root) -> int {
    if (!p_root) { return 0; }
    int lh = tree_height(p_root->left);
    int rh = tree_height(p_root->right);

    int ldia = tree_diameter(p_root->left);
    int rdia = tree_diameter(p_root->right);
    return max(lh + rh + 1, max(ldia, rdia));
}

// -----------------------------    Diameter of Binary Tree - 2
// ---------------------------- Time complexity = O(n)
auto tree_diameter(Node* p_root, int& height) -> int {
    if (!p_root) {
        height = 0;
        return 0;
    }
    int lh = 0;
    int rh = 0;
    int ldia = tree_diameter(p_root->left, lh);
    int rdia = tree_diameter(p_root->right, rh);
    height = max(lh, rh) + 1;
    return max(lh + rh + 1, max(ldia, rdia));
}

// -----------------------------    Sum Replacement of Binary Tree
// ----------------------------

void sum_replacement(Node*& root) {
    if (!root) { return; }
    sum_replacement(root->left);
    sum_replacement(root->right);
    if (root->left) { root->val += root->left->val; }
    if (root->right) { root->val += root->right->val; }
}

// -----------------------------    Check Balanced Binary Tree
// ----------------------------
auto is_balanced(Node* p_root, int& height) -> bool {
    if (!p_root) { return true; }
    int lh = 0;
    int rh = 0;
    if (!is_balanced(p_root->left, lh)) { return false; }
    if (!is_balanced(p_root->right, rh)) { return false; }
    height = max(lh, rh) + 1;
    int diff = abs(lh - rh);
    return diff <= 1;
}

// -----------------------------    Right View of Binary Tree
// ----------------------------

auto right_view(Node* p_root) -> vector<int> {
    vector<int> view;
    if (!p_root) { return view; }
    queue<Node*> st;
    st.push(p_root);
    while (!st.empty()) {
        int n = st.size();
        for (int i = 0; i < n; i++) {
            p_root = st.front();
            st.pop();
            if (p_root->left) { st.push(p_root->left); }
            if (p_root->right) { st.push(p_root->right); }
            if (i == n - 1) { view.push_back(p_root->val); }
        }
    }
    return view;
}

// -----------------------------    Top View of Binary Tree
// ----------------------------
auto top_view(Node* p_root) -> vector<int> {
    if (!p_root) { return {}; }

    map<int, int> mp;
    queue<pair<Node*, int>> q;
    q.emplace(p_root, 0);
    while (!q.empty()) {
        p_root = q.front().first;
        int view_idx = q.front().second;
        q.pop();
        if (mp.find(view_idx) == mp.end()) { mp[view_idx] = p_root->val; }
        if (p_root->left) { q.emplace(p_root->left, view_idx - 1); }
        if (p_root->right) { q.emplace(p_root->right, view_idx + 1); }
    }
    vector<int> view;
    for (auto i : mp) {
        view.push_back(i.second);
    }
    return view;
}

// -----------------------------    Bottom View of Binary Tree
// ----------------------------
auto bottom_view(Node* p_root) -> vector<int> {
    if (!p_root) { return {}; }

    map<int, int> mp;
    queue<pair<Node*, int>> q;
    q.emplace(p_root, 0);
    while (!q.empty()) {
        p_root = q.front().first;
        int view_idx = q.front().second;
        q.pop();
        mp[view_idx] = p_root->val;
        if (p_root->left) { q.emplace(p_root->left, view_idx - 1); }
        if (p_root->right) { q.emplace(p_root->right, view_idx + 1); }
    }
    vector<int> view;
    for (auto i : mp) {
        view.push_back(i.second);
    }
    return view;
}

// -----------------------------    Lowest Common Ancestor Recursively
// ----------------------------
//*     Soution 2: Can also be solved be storing the path to both nodes and
// finding last common path node.
//*     Time Complexity=O(n)

auto lca(Node* p_root, int n1, int n2) -> Node* {
    if (!p_root) { return nullptr; }
    if (p_root->val == n1 || p_root->val == n2) { return p_root; }
    Node* left = lca(p_root->left, n1, n2);
    Node* right = lca(p_root->right, n1, n2);
    if (left && right) { return p_root; }
    if (!left && !right) { return nullptr; }
    return left ? left : right;
}

// -----------------------------    Shortest Distance b/w 2 Nodes
// ----------------------------

auto find_dist(Node* p_root, int k, int dist) -> int {
    if (!p_root) { return -1; }
    if (p_root->val == k) { return dist; }
    int left = find_dist(p_root->left, k, dist + 1);
    if (left != -1) { return left; }
    return find_dist(p_root->right, k, dist + 1);
}

// Returns -1 if one of the nodes is not in the tree
auto dist_nodes(Node* p_root, int n1, int n2) -> int {
    Node* ancestor = lca(p_root, n1, n2);

    int d1 = find_dist(ancestor, n1, 0);
    int d2 = find_dist(ancestor, n2, 0);

    if (d1 == -1 || d2 == -1) { return -1; }
    return d1 + d2;
}

// -----------------------------    Flatten the Binary Tree
// ----------------------------

auto flatten_tree(Node* p_head) -> Node* {
    stack<Node*> st;

    // Create a dummy node to help construct the flattened tree
    Node dummy_node(-1);
    Node* dummy = &dummy_node;
    Node* temp = dummy;  // Pointer to track the last node in the new list
    Node* root = p_head;

    while (!st.empty() || root) {
        while (root) {
            // If the current node has a right child, push it to the stack
            if (root->right) { st.push(root->right); }

            // Link current node to the flattened list
            dummy->right = root;    // Use right pointer for flattened list
            dummy->left = nullptr;  // Ensure left is null
            dummy = root;           // Move dummy to the current node

            // Move to left child (pre-order traversal)
            root = root->left;
        }

        // If the left chain is exhausted, pop from the stack
        if (!st.empty()) {
            root = st.top();
            st.pop();
        }
    }

    // Return the right child of dummy, which is the actual head of flattened
    // tree
    return temp->right;
}

// -----------------------------    Max Path Sum in Binary Tree
// ----------------------------

auto max_path_sum(Node* p_root, int& max_sum) -> int {
    if (!p_root) { return 0; }

    int left = max(0, max_path_sum(p_root->left, max_sum));
    int right = max(0, max_path_sum(p_root->right, max_sum));

    int current = p_root->val + left + right;  // max path *through* this node
    max_sum = max(max_sum, current);           // update global max

    return p_root->val + max(left, right);  // return max path *going up*
}

// Random tree with values[start] to values[end - 1] in in-order
auto random_tree(Pool<Node>& pool, const vector<int>& values, int start,
                 int end, mt19937& generator) -> Node* {
    if (start >= end) { return nullptr; }
    int root = start + generator() % (end - start);
    Node* node = pool.make(values[root]);
    node->left = random_tree(pool, values, start, root, generator);
    node->right = random_tree(pool, values, root + 1, end, generator);
    return node;
}

// Position of a node, found with a simple recursive preorder walk
struct Place {
    Node* p_node;
    Node* p_parent;
    int depth;
    int column;
};

void collect(Node* p_node, Node* p_parent, int depth, int column,
             vector<Place>& places) {
    if (!p_node) { return; }
    places.push_back({p_node, p_parent, depth, column});
    collect(p_node->left, p_node, depth + 1, column - 1, places);
    collect(p_node->right, p_node, depth + 1, column + 1, places);
}

// All values on the way from one node to another
auto path_between(const vector<Place>& places, size_t from,
                  size_t to) -> vector<int> {
    auto parent_of = [&places](size_t i) {
        size_t parent = 0;
        while (places[parent].p_node != places[i].p_parent) {
            parent++;
        }
        return parent;
    };
    vector<int> path;
    while (from != to) {
        size_t& deeper = places[from].depth >= places[to].depth ? from : to;
        path.push_back(places[deeper].p_node->val);
        deeper = parent_of(deeper);
    }
    path.push_back(places[from].p_node->val);
    return path;
}

auto brute_force_balanced(Node* p_root) -> bool {
    if (!p_root) { return true; }
    int diff = tree_height(p_root->left) - tree_height(p_root->right);
    return abs(diff) <= 1 && brute_force_balanced(p_root->left) &&
           brute_force_balanced(p_root->right);
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        Pool<Node> pool;
        int n = 1 + generator() % 10;
        vector<int> inorder(41);  // distinct values, some are negative
        iota(inorder.begin(), inorder.end(), -20);
        shuffle(inorder.begin(), inorder.end(), generator);
        inorder.resize(n);
        Node* root = random_tree(pool, inorder, 0, n, generator);
        auto name = fmt::format(" (tree {}, in-order {})", i, inorder);

        vector<Place> places;
        collect(root, nullptr, 0, 0, places);

        // Expected results from the places. They are in preorder, so at the
        // same depth the leftmost node comes first.
        vector<int> preorder;
        map<int, vector<int>> levels;
        map<int, Place> top;
        map<int, Place> bottom;
        int sum = 0;
        for (const auto& place : places) {
            int val = place.p_node->val;
            sum += val;
            preorder.push_back(val);
            levels[place.depth].push_back(val);
            auto [first, is_new] = top.try_emplace(place.column, place);
            if (!is_new && place.depth < first->second.depth) {
                first->second = place;
            }
            auto [last, added] = bottom.try_emplace(place.column, place);
            if (!added && place.depth >= last->second.depth) {
                last->second = place;
            }
        }
        vector<int> level_order;
        vector<int> right;
        for (const auto& [depth, values] : levels) {
            level_order.insert(level_order.end(), values.begin(), values.end());
            right.push_back(values.back());
        }
        auto values_of = [](const map<int, Place>& view) {
            vector<int> values;
            for (const auto& [column, place] : view) {
                values.push_back(place.p_node->val);
            }
            return values;
        };

        vector<int> actual;
        in_order_traversal(root, actual);
        check_equal(actual, inorder, "in-order" + name);
        actual.clear();
        pre_order_traversal(root, actual);
        check_equal(actual, preorder, "preorder" + name);
        actual.clear();
        int height = levels.size();
        check_equal(level_order_traversal(root, actual), height,
                    "levels" + name);
        check_equal(actual, level_order, "level order" + name);
        check_equal(top_view(root), values_of(top), "top view" + name);
        check_equal(bottom_view(root), values_of(bottom), "bottom view" + name);
        check_equal(right_view(root), right, "right view" + name);
        check_equal(count_nodes(root), n, "count" + name);
        check_equal(sum_nodes(root), sum, "sum" + name);
        check_equal(tree_height(root), height, "height" + name);
        int balanced_height = 0;
        check_equal(is_balanced(root, balanced_height),
                    brute_force_balanced(root), "balanced" + name);

        // Rebuild the tree from its traversals
        vector<int> postorder;
        post_order_traversal(root, postorder);
        int idx = 0;
        Node* from_pre =
            build_tree_pre_order(pool, preorder, inorder, 0, n - 1, idx);
        idx = n - 1;
        Node* from_post =
            build_tree_post_order(pool, postorder, inorder, 0, n - 1, idx);
        for (Node* copy : {from_pre, from_post}) {
            actual.clear();
            pre_order_traversal(copy, actual);
            check_equal(actual, preorder, "preorder of rebuilt tree" + name);
            actual.clear();
            in_order_traversal(copy, actual);
            check_equal(actual, inorder, "in-order of rebuilt tree" + name);
        }

        // Every pair of nodes
        int longest = 0;
        int best_sum = INT_MIN;
        for (size_t from = 0; from < places.size(); from++) {
            for (size_t to = 0; to < places.size(); to++) {
                auto path = path_between(places, from, to);
                int nodes = path.size();
                longest = max(longest, nodes);
                best_sum =
                    max(best_sum, accumulate(path.begin(), path.end(), 0));
                check_equal(dist_nodes(root, places[from].p_node->val,
                                       places[to].p_node->val),
                            nodes - 1, "distance" + name);
            }
        }
        check_equal(dist_nodes(root, inorder[0], 100), -1,
                    "distance to a missing node" + name);
        int diameter_height = 0;
        check_equal(tree_diameter(root), longest, "diameter" + name);
        check_equal(tree_diameter(root, diameter_height), longest,
                    "diameter in O(n)" + name);
        int max_sum = INT_MIN;
        max_path_sum(root, max_sum);
        check_equal(max_sum, best_sum, "max path sum" + name);

        // These two change the tree
        Node* flat = flatten_tree(root);
        actual.clear();
        for (Node* node = flat; node; node = node->right) {
            check_equal(node->left == nullptr, true, "flat has no left" + name);
            actual.push_back(node->val);
        }
        check_equal(actual, preorder, "flatten_tree" + name);
        sum_replacement(flat);
        check_equal(flat->val, sum, "sum_replacement" + name);
    }
}

void print_measures(Node* tree) {
    vector<int> arr;
    print("Levels:", level_order_traversal(tree, arr));
    for (auto i : arr) {
        put(i, ',');
    }
    print("\nNo. of nodes", count_nodes(tree));
    print("Sum of Nodes", sum_nodes(tree));
    print("Height of Tree", tree_height(tree));
    print("Diameter of Tree", tree_diameter(tree));
    int height = 0;
    print("Diameter of tree", tree_diameter(tree, height));
}

void print_views(Node* root) {
    print("Top view of Binary Tree:", fmt::join(top_view(root), " "));
    print("Bottom view of Binary Tree:", fmt::join(bottom_view(root), " "));
    print("Right view of Binary Tree:", fmt::join(right_view(root), " "));

    put("MAX Path Sum : ");
    int max = INT_MIN;
    max_path_sum(root, max);
    print(max);
}

void demo() {
    Pool<Node> pool;
    Node* root = pool.make(1);
    root->left = pool.make(2);
    root->right = pool.make(3);
    root->left->left = pool.make(4);
    root->left->right = pool.make(5);
    root->right->left = pool.make(6);
    root->right->right = pool.make(7);

    vector<int> preorder;
    pre_order_traversal(root, preorder);
    put("PreOrder Traversal : ");
    for (auto i : preorder) {
        put(i, " -> ");
    }
    print();

    vector<int> inorder;
    in_order_traversal(root, inorder);
    put("Inorder Traversal : ");
    for (auto i : inorder) {
        put(i, " -> ");
    }
    print();

    int idx = 0;
    Node* tree = build_tree_pre_order(pool, preorder, inorder, 0,
                                      inorder.size() - 1, idx);
    print_measures(tree);
    display(root);
    sum_replacement(root);
    display(root);
    int height = 0;
    print(is_balanced(root, height));

    print(dist_nodes(root, 11, 6));

    print_views(root);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
