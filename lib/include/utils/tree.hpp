#pragma once

#include <fmt/core.h>

#include <string>

// Helpers for binary trees. They work with any node type that has the members
// val, left and right.

template <typename TreeNode>
void delete_tree(TreeNode* p_root) {
    if (p_root == nullptr) { return; }
    delete_tree(p_root->left);
    delete_tree(p_root->right);
    delete p_root;
}

// Prints the tree sideways: right subtree on top, left subtree below
template <typename TreeNode>
void display(TreeNode* p_root, const std::string& prefix = "",
             bool is_left = true) {
    if (p_root == nullptr) {
        fmt::print("Empty tree");
        return;
    }

    if (p_root->right) {
        display(p_root->right, prefix + (is_left ? "│   " : "    "), false);
    }

    fmt::print("{}{}{}\n", prefix, is_left ? "└── " : "┌── ", p_root->val);

    if (p_root->left) {
        display(p_root->left, prefix + (is_left ? "    " : "│   "), true);
    }
}
