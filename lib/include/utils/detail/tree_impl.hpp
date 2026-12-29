#pragma once

// Internals of utils/tree.hpp. Include that file instead.

#include <fmt/format.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace tree_detail {

using Row = std::vector<std::string>;  // one visible character per element

// A drawn subtree. The rows can have different lengths.
struct Drawing {
    std::vector<Row> rows;
    int width = 0;
    int root = 0;  // column of the root's center
};

// Splits UTF-8 text into characters
inline auto characters(std::string_view text) -> Row {
    Row row;
    for (char byte : text) {
        bool continues = (static_cast<unsigned char>(byte) & 0xC0U) == 0x80U;
        if (continues && !row.empty()) {
            row.back() += byte;
        } else {
            row.emplace_back(1, byte);
        }
    }
    return row;
}

inline void write(Row& row, int column, const Row& text) {
    size_t end = static_cast<size_t>(column) + text.size();
    if (row.size() < end) { row.resize(end, " "); }
    std::copy(text.begin(), text.end(), row.begin() + column);
}

// Moves a drawing to the right
inline void shift(Drawing& drawing, int columns) {
    for (auto& row : drawing.rows) {
        row.insert(row.begin(), static_cast<size_t>(columns), " ");
    }
    drawing.width += columns;
    drawing.root += columns;
}

template <typename TreeNode>
auto draw(const TreeNode* p_root) -> Drawing {
    const Row label = characters(fmt::format("{}", p_root->val));
    const int size = static_cast<int>(label.size());
    const int half = (size - 1) / 2;
    if (!p_root->left && !p_root->right) { return {{label}, size, half}; }

    const int gap = 2;  // between the two subtrees
    Drawing left;
    Drawing right;
    if (p_root->left) { left = draw(p_root->left); }
    if (p_root->right) { right = draw(p_root->right); }

    // Put the root between its children, or beside an only child
    int center = 0;
    if (p_root->left && p_root->right) {
        shift(right, left.width + gap);
        center = (left.root + right.root) / 2;
    } else {
        center = p_root->left ? left.root + gap : right.root - gap;
    }

    // Make room if the label would start left of the first column
    const int missing = std::max(0, half - center);
    if (p_root->left) { shift(left, missing); }
    if (p_root->right) { shift(right, missing); }
    center += missing;

    Row line;
    const int from = p_root->left ? left.root : center;
    const int to = p_root->right ? right.root : center;
    write(line, from, Row(static_cast<size_t>(to - from + 1), "─"));
    if (p_root->left) { write(line, from, {"┌"}); }
    if (p_root->right) { write(line, to, {"┐"}); }
    const char* corner = !p_root->left ? "└" : !p_root->right ? "┘" : "┴";
    write(line, center, {corner});

    Row top;
    write(top, center - half, label);
    Drawing result{
        {top, line},
        0, center
    };
    for (size_t i = 0; i < std::max(left.rows.size(), right.rows.size()); i++) {
        Row row = i < left.rows.size() ? left.rows[i] : Row{};
        if (i < right.rows.size()) {
            const Row& other = right.rows[i];
            row.resize(std::max(row.size(), other.size()), " ");
            // The right subtree starts after the left one, so only its indent
            // overlaps
            for (size_t j = 0; j < other.size(); j++) {
                if (other[j] != " ") { row[j] = other[j]; }
            }
        }
        result.rows.push_back(row);
    }
    for (const auto& row : result.rows) {
        result.width = std::max(result.width, static_cast<int>(row.size()));
    }
    return result;
}

inline auto terminal_width() -> int {
    winsize size{};
    bool known = ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0;
    return known && size.ws_col > 0 ? size.ws_col : 120;
}

// Right subtree on top, left subtree below. Fits trees of any width.
template <typename TreeNode>
void display_sideways(const TreeNode* p_root, const std::string& prefix = "",
                      bool is_left = true) {
    if (p_root->right) {
        display_sideways(p_root->right, prefix + (is_left ? "│   " : "    "),
                         false);
    }
    fmt::print("{}{}{}\n", prefix, is_left ? "└── " : "┌── ", p_root->val);
    if (p_root->left) {
        display_sideways(p_root->left, prefix + (is_left ? "    " : "│   "),
                         true);
    }
}

template <typename TreeNode>
auto to_text(const TreeNode* p_root) -> std::string {
    if (p_root == nullptr) { return "Empty tree\n"; }
    std::string text;
    for (const auto& row : draw(p_root).rows) {
        text += fmt::format("{}\n", fmt::join(row, ""));
    }
    return text;
}

template <typename TreeNode>
void show(const TreeNode* p_root) {
    if (p_root != nullptr && draw(p_root).width > terminal_width()) {
        display_sideways(p_root);
        return;
    }
    fmt::print("{}", to_text(p_root));
}

}  // namespace tree_detail
