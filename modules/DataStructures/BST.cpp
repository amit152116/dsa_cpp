// Binary search tree: insert, search, delete, build and validate.
// Idea: everything smaller is on the left, everything larger on the right.
// Time: O(h) per operation for height h, space: O(h)

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/tree.hpp"

#include <bits/stdc++.h>
using namespace std;

struct Node {
  public:

    int val;
    Node* left{nullptr};
    Node* right;

    explicit Node(int key) : val(key), right(nullptr) {}
};

auto insert_in_bst(Node* p_root, int val) -> Node* {
    if (p_root == nullptr) { return new Node(val); }
    if (val < p_root->val) {
        p_root->left = insert_in_bst(p_root->left, val);
    } else {
        p_root->right = insert_in_bst(p_root->right, val);
    }
    return p_root;
}

// -----------------------------    Search in BST ----------------------------

auto search_in_bst(Node* p_root, int key) -> Node* {
    if (p_root == nullptr) { return nullptr; }
    if (p_root->val == key) { return p_root; }
    if (p_root->val > key) { return search_in_bst(p_root->left, key); }
    return search_in_bst(p_root->right, key);
}

auto in_order_succesor(Node* p_root) -> Node* {
    Node* curr = p_root;
    while (curr && curr->left) {
        curr = curr->left;
    }
    return curr;
}

// -----------------------------    Delete node in BST
// ----------------------------

auto delete_in_bst(Node* p_root, int key) -> Node* {
    if (!p_root) { return nullptr; }  // key not found
    if (p_root->val > key) {
        p_root->left = delete_in_bst(p_root->left, key);
    } else if (p_root->val < key) {
        p_root->right = delete_in_bst(p_root->right, key);
    } else {
        if (!p_root->left) {
            Node* temp = p_root->right;
            delete (p_root);
            return temp;
        }
        if (!p_root->right) {
            Node* temp = p_root->left;
            delete (p_root);
            return temp;
        }
        Node* temp = in_order_succesor(p_root->right);
        p_root->val = temp->val;
        p_root->right = delete_in_bst(p_root->right, temp->val);
    }
    return p_root;
}

// -----------------------------    Build a BST from Preorder
// ----------------------------
// i is the index of the next value to use, start with 0
auto build_tree_preorder(const vector<int>& arr, size_t& i, int min = INT_MIN,
                         int max = INT_MAX) -> Node* {
    if (i >= arr.size()) { return nullptr; }
    Node* curr = nullptr;
    if (arr[i] >= min && arr[i] <= max) {
        curr = new Node(arr[i]);
        i++;
        if (i < arr.size() && curr->val >= arr[i]) {
            curr->left = build_tree_preorder(arr, i, min, curr->val);
        }
        if (i < arr.size() && curr->val <= arr[i]) {
            curr->right = build_tree_preorder(arr, i, curr->val, max);
        }
    }
    return curr;
}

// -----------------------------    Valid Binary Search Tree
// ----------------------------

// The limits are long long, so that INT_MIN and INT_MAX are valid values
auto is_valid_bst(Node* p_root, long long min = LLONG_MIN,
                  long long max = LLONG_MAX) -> bool {
    if (!p_root) { return true; }
    if (p_root->val >= max || p_root->val <= min) { return false; }
    bool left = is_valid_bst(p_root->left, min, p_root->val);
    bool right = is_valid_bst(p_root->right, p_root->val, max);
    return left && right;
}

// -----------------------------    Build a BST from Inorder/Sorted Array
// ----------------------------
auto build_tree_sorted(vector<int> arr, int start, int end) -> Node* {
    if (start > end) { return nullptr; }
    int mid = start + (end - start) / 2;
    Node* curr = new Node(arr[mid]);
    curr->left = build_tree_sorted(arr, start, mid - 1);
    curr->right = build_tree_sorted(arr, mid + 1, end);
    return curr;
}

// -----------------------------    No. of Unique BST from n nodes
// ----------------------------
// The returned trees share subtrees, so free them with delete_shared_trees()
auto generate_bst(int start, int end) -> vector<Node*> {
    vector<Node*> list;
    if (start > end) {
        list.push_back(nullptr);
        return list;
    }

    for (int i = start; i <= end; i++) {
        vector<Node*> left_subtree = generate_bst(start, i - 1);
        vector<Node*> right_subtree = generate_bst(i + 1, end);

        for (auto* left : left_subtree) {
            for (auto* right : right_subtree) {
                Node* curr = new Node(i);
                curr->left = left;
                curr->right = right;
                list.push_back(curr);
            }
        }
    }
    return list;
}

void collect_nodes(Node* p_root, unordered_set<Node*>& nodes) {
    if (p_root == nullptr || !nodes.insert(p_root).second) { return; }
    collect_nodes(p_root->left, nodes);
    collect_nodes(p_root->right, nodes);
}

// Deletes every node once, even if several trees point to it
void delete_shared_trees(const vector<Node*>& trees) {
    unordered_set<Node*> nodes;
    for (auto* root : trees) {
        collect_nodes(root, nodes);
    }
    for (auto* node : nodes) {
        delete node;
    }
}

// -----------------------------    Recover Binary Tree
// ----------------------------

//*         https://leetcode.com/problems/recover-binary-search-tree/

auto recover_tree(Node* /*root*/) -> Node* { return nullptr; }

//  -------------------------    Insert and Delete in AVL Tree
//  -------------------------
// ! Incomplete
auto left_rotate(Node*& root) -> Node* {
    Node* left = root->left;
    root->left = left->right;
    left->right = root;
    return left;
}

auto right_rotate(Node*& root) -> Node* {
    Node* right = root->right;
    root->right = right->left;
    right->left = root;
    return right;
}

auto avl_tree(Node* p_root, int& height) -> Node* {
    if (!p_root) { return nullptr; }
    int lh = 0;
    int rh = 0;
    Node* left = avl_tree(p_root->left, lh);
    Node* right = avl_tree(p_root->right, rh);
    if (abs(lh - rh) > 1) {
        if (lh > rh) {
            if (p_root->val) {}
        } else {
            if (p_root->val) {}
        }
    }
    height = 1 + max(lh, rh);
    return p_root;
}

void in_order(Node* p_root, vector<int>& arr) {
    if (!p_root) { return; }
    in_order(p_root->left, arr);
    arr.push_back(p_root->val);
    in_order(p_root->right, arr);
}

void pre_order(Node* p_root, vector<int>& arr) {
    if (!p_root) { return; }
    arr.push_back(p_root->val);
    pre_order(p_root->left, arr);
    pre_order(p_root->right, arr);
}

void check_in_order(Node* p_root, const vector<int>& expected,
                    const string& name) {
    vector<int> actual;
    in_order(p_root, actual);
    check_equal(actual, expected, name);
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 500; i++) {
        // Insert, search and delete, with duplicates
        Node* root = nullptr;
        vector<int> values;
        for (int j = 0; j < 40; j++) {
            int val = generator() % 20;
            auto pos = lower_bound(values.begin(), values.end(), val);
            bool found = pos != values.end() && *pos == val;
            Node* node = search_in_bst(root, val);
            check_equal(node != nullptr && node->val == val, found,
                        fmt::format("search {} in {}", val, values));
            if (generator() % 2 == 0) {
                root = insert_in_bst(root, val);
                values.insert(pos, val);
            } else {
                root = delete_in_bst(root, val);
                if (found) { values.erase(pos); }
            }
            check_in_order(root, values, "in-order after insert or delete");
        }
        delete_tree(root);

        // Build from preorder and from a sorted array
        set<int> distinct(values.begin(), values.end());
        values.assign(distinct.begin(), distinct.end());
        auto shuffled = values;
        shuffle(shuffled.begin(), shuffled.end(), generator);
        root = nullptr;
        for (int val : shuffled) {
            root = insert_in_bst(root, val);
        }
        vector<int> expected;
        pre_order(root, expected);
        size_t next = 0;
        Node* copy = build_tree_preorder(expected, next);
        vector<int> actual;
        pre_order(copy, actual);
        check_equal(actual, expected, "build_tree_preorder");
        Node* balanced =
            build_tree_sorted(values, 0, static_cast<int>(values.size()) - 1);
        check_in_order(balanced, values, "build_tree_sorted");
        delete_tree(root);
        delete_tree(copy);
        delete_tree(balanced);
    }

    // Trees of any shape: valid if the in-order values strictly increase
    const vector<int> candidates = {INT_MIN, 1, 2, 3, INT_MAX};
    for (int i = 0; i < 1000; i++) {
        Node root(candidates[generator() % 5]);
        Node left(candidates[generator() % 5]);
        Node right(candidates[generator() % 5]);
        Node inner(candidates[generator() % 5]);
        root.left = &left;
        root.right = &right;
        (generator() % 2 == 0 ? left.right : right.left) = &inner;
        vector<int> arr;
        in_order(&root, arr);
        set<int> sorted(arr.begin(), arr.end());  // sorted, no duplicates
        bool increasing = arr == vector<int>(sorted.begin(), sorted.end());
        check_equal(is_valid_bst(&root), increasing,
                    fmt::format("is_valid_bst with in-order {}", arr));
    }

    // The number of BSTs with n nodes is the Catalan number
    const vector<size_t> catalan = {1, 1, 2, 5, 14, 42, 132};
    for (int n = 0; n <= 6; n++) {
        auto trees = generate_bst(1, n);
        set<vector<int>> shapes;
        for (auto* tree : trees) {
            check_equal(is_valid_bst(tree), true, "generated BST is valid");
            vector<int> arr;
            pre_order(tree, arr);
            shapes.insert(arr);
        }
        check_equal(trees.size(), catalan[n], fmt::format("BSTs of {}", n));
        check_equal(shapes.size(), catalan[n], "BSTs are different");
        delete_shared_trees(trees);
    }
}

void demo() {
    Node* root = new Node(50);
    insert_in_bst(root, 40);
    insert_in_bst(root, 70);
    insert_in_bst(root, 60);
    insert_in_bst(root, 90);
    display(root);

    root = delete_in_bst(root, 50);
    display(root);
    delete_tree(root);

    vector<int> arr = {7, 5, 4, 6, 8, 9, 8, 12};
    size_t next = 0;
    Node* tree = build_tree_preorder(arr, next);
    display(tree);

    vector<int> sorted = {1, 2, 3, 4, 5, 6, 7};
    root = build_tree_sorted(sorted, 0, sorted.size() - 1);
    display(root);

    print("Is Tree is valid BST?", is_valid_bst(root));

    vector<Node*> trees = generate_bst(1, 7);
    for (auto* i : trees) {
        display(i);
        print();
    }

    delete_tree(tree);
    delete_tree(root);
    delete_shared_trees(trees);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
