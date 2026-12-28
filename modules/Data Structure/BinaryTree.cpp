#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

class Node {
  public:

    int val;
    Node* left{nullptr};
    Node* right{nullptr};

    explicit Node(int val) : val(val) {}
};

void delete_tree(Node* p_root) {
    if (p_root == nullptr) { return; }
    delete_tree(p_root->left);
    delete_tree(p_root->right);
    delete p_root;
}

void display(Node* p_root, const string& prefix = "", bool is_left = true) {
    if (p_root == nullptr) {
        cout << "Empty tree";
        return;
    }

    if (p_root->right) {
        display(p_root->right, prefix + (is_left ? "│   " : "    "), false);
    }

    cout << prefix + (is_left ? "└── " : "┌── ") + to_string(p_root->val) +
                "\n";

    if (p_root->left) {
        display(p_root->left, prefix + (is_left ? "    " : "│   "), true);
    }
}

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
void level_order_traversal(Node* p_root, vector<int>& arr) {
    queue<Node*> st;
    st.push(p_root);
    int level = 1;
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
    cout << "Levels: " << level << '\n';
}

// -----------------------------    Build Tree using Inorder and Preorder
// ----------------------------
auto search(vector<int> inorder, int start, int end, int key) -> int {
    for (int i = start; i <= end; i++) {
        if (inorder[i] == key) { return i; }
    }
    return -1;
}

auto build_tree_pre_order(vector<int> preorder, const vector<int>& inorder,
                          int start, int end) -> Node* {
    if (start > end) { return nullptr; }
    static int idx = 0;
    int curr = preorder[idx];
    idx++;
    Node* node = new class Node(curr);
    int pos = search(inorder, start, end, curr);
    node->left = build_tree_pre_order(preorder, inorder, start, pos - 1);
    node->right = build_tree_pre_order(preorder, inorder, pos + 1, end);
    return node;
}

// -----------------------------    Build Tree using Inorder and Postorder
// ----------------------------
auto build_tree_post_order(vector<int> postorder, const vector<int>& inorder,
                           int start, int end) -> Node* {
    if (start > end) { return nullptr; }
    static int idx = postorder.size() - 1;
    int curr = postorder[idx];
    idx--;
    Node* node = new Node(curr);
    int pos = search(inorder, start, end, curr);

    node->right = build_tree_post_order(postorder, inorder, pos + 1, end);
    node->left = build_tree_post_order(postorder, inorder, start, pos - 1);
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

void right_view(Node* p_root) {
    queue<Node*> st;
    st.push(p_root);
    int sum = 0;
    while (!st.empty()) {
        int n = st.size();
        for (int i = 0; i < n; i++) {
            p_root = st.front();
            st.pop();
            if (p_root->left) { st.push(p_root->left); }
            if (p_root->right) { st.push(p_root->right); }
            if (i == n - 1) { sum += p_root->val; }
        }
    }
}

// -----------------------------    Top View of Binary Tree
// ----------------------------
void top_view(Node* p_root) {
    if (!p_root) { return; }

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
    for (auto i : mp) {
        cout << i.second << ' ';
    }
}

// -----------------------------    Bottom View of Binary Tree
// ----------------------------
void bottom_view(Node* p_root) {
    if (!p_root) { return; }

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
    for (auto i : mp) {
        cout << i.second << ' ';
    }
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

auto dist_nodes(Node* p_root, int n1, int n2) -> int {
    Node* ancestor = lca(p_root, n1, n2);

    int d1 = find_dist(ancestor, n1, 0);
    int d2 = find_dist(ancestor, n2, 0);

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

auto main() -> int {
    Node* root = new Node(1);
    root->left = new Node(2);
    root->right = new Node(3);
    root->left->left = new Node(4);
    root->left->right = new Node(5);
    root->right->left = new Node(6);
    root->right->right = new Node(7);

    vector<int> preorder;
    pre_order_traversal(root, preorder);
    cout << "PreOrder Traversal : ";
    for (auto i : preorder) {
        cout << i << " -> ";
    }
    cout << '\n';

    vector<int> inorder;
    in_order_traversal(root, inorder);
    cout << "Inorder Traversal : ";
    for (auto i : inorder) {
        cout << i << " -> ";
    }
    cout << '\n';

    Node* tree = build_tree_pre_order(preorder, inorder, 0, inorder.size() - 1);
    vector<int> arr;
    level_order_traversal(tree, arr);
    for (auto i : arr) {
        cout << i << ',';
    }
    cout << '\n' << "No. of nodes " << count_nodes(tree) << '\n';
    cout << "Sum of Nodes " << sum_nodes(tree) << '\n';
    cout << "Height of Tree " << tree_height(tree) << '\n';
    cout << "Diameter of Tree " << tree_diameter(tree) << '\n';
    int height = 0;
    cout << "Diameter of tree " << tree_diameter(tree, height) << '\n';
    display(root);
    sum_replacement(root);
    display(root);
    height = 0;
    cout << is_balanced(root, height) << '\n';

    cout << dist_nodes(root, 11, 6) << '\n' << '\n';

    cout << "Top view of Binary Tree: ";
    top_view(root);
    cout << '\n';
    cout << "Bottom view of Binary Tree: ";
    bottom_view(root);
    cout << '\n';

    cout << "MAX Path Sum : ";
    int max = INT_MIN;
    max_path_sum(root, max);
    cout << max << '\n';

    delete_tree(root);
    delete_tree(tree);
    return 0;
}
