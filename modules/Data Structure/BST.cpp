#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

struct Node {
  public:

    int val;
    Node* left{nullptr};
    Node* right;

    explicit Node(int key) : val(key), right(nullptr) {}
};

void delete_tree(Node* p_root) {
    if (p_root == nullptr) { return; }
    delete_tree(p_root->left);
    delete_tree(p_root->right);
    delete p_root;
}

auto insert_in_bst(Node* p_root, int val) -> Node* {
    if (p_root == nullptr) { return new Node(val); }
    if (val < p_root->val) {
        p_root->left = insert_in_bst(p_root->left, val);
    } else {
        p_root->right = insert_in_bst(p_root->right, val);
    }
    return p_root;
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
auto build_tree_preorder(vector<int> arr, int min = INT_MIN,
                         int max = INT_MAX) -> Node* {
    static size_t i = 0;
    Node* curr = nullptr;
    if (arr[i] >= min && arr[i] <= max) {
        curr = new Node(arr[i]);
        i++;
        if (i >= arr.size()) { return curr; }
        if (curr->val >= arr[i]) {
            curr->left = build_tree_preorder(arr, min, curr->val);
        }
        if (curr->val <= arr[i]) {
            curr->right = build_tree_preorder(arr, curr->val, max);
        }
    }
    return curr;
}

// -----------------------------    Valid Binary Search Tree
// ----------------------------

auto is_valid_bst(Node* p_root, int min = INT_MIN, int max = INT_MAX) -> bool {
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

auto main() -> int {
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
    Node* tree = build_tree_preorder(arr);
    display(tree);

    vector<int> sorted = {1, 2, 3, 4, 5, 6, 7};
    root = build_tree_sorted(sorted, 0, sorted.size() - 1);
    display(root);

    cout << "Is Tree is valid BST? " << is_valid_bst(root) << '\n';

    vector<Node*> trees = generate_bst(1, 7);
    for (auto* i : trees) {
        display(i);
        cout << '\n' << '\n' << '\n';
    }

    delete_tree(tree);
    delete_tree(root);
    delete_shared_trees(trees);
    return 0;
}
