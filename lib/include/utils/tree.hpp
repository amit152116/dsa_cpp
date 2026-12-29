#pragma once

#include "utils/detail/tree_impl.hpp"

#include <string>

// Helpers for binary trees. They work with any node type that has the members
// val, left and right.
//
//     display(root);
//
//        50
//     ┌──┴──┐
//     40    70
//         ┌─┴─┐
//         60  90

// The tree as text, with the root on top
template <typename TreeNode>
auto tree_to_string(const TreeNode* p_root) -> std::string {
    return tree_detail::to_text(p_root);
}

// Prints the tree with the root on top, or sideways if it is too wide for the
// terminal
template <typename TreeNode>
void display(const TreeNode* p_root) {
    tree_detail::show(p_root);
}
