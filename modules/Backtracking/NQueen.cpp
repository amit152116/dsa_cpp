// Places n queens on an n x n board so that none attacks another.
// Idea: backtracking, one row at a time. Undo a queen if the next rows fail.
// Time: O(n!), space: O(n^2)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto is_safe(const vector<vector<int>>& board, int row, int col,
             int n) -> bool {
    int i = 0;
    int j = 0;

    for (i = 0; i < row; i++) {
        if (board[i][col]) { return false; }
    }

    for (i = row, j = col; i >= 0 && j >= 0; i--, j--) {
        if (board[i][j]) { return false; }
    }

    for (i = row, j = col; i >= 0 && j < n; j++, i--) {
        if (board[i][j]) { return false; }
    }

    return true;
}

auto n_queen(vector<vector<int>>& board, int n, int row) -> bool {
    if (row >= n) { return true; }

    for (int i = 0; i < n; i++) {
        if (is_safe(board, row, i, n)) {
            board[row][i] = 1;

            if (n_queen(board, n, row + 1)) { return true; }
            board[row][i] = 0;
        }
    }
    return false;
}

void self_check() {
    for (int n = 1; n <= 10; n++) {
        vector<vector<int>> board(n, vector<int>(n, 0));
        // There is a solution for every n except 2 and 3
        bool solved = n_queen(board, n, 0);
        check_equal(solved, n != 2 && n != 3, fmt::format("{} queens", n));

        vector<pair<int, int>> queens;
        for (int row = 0; row < n; row++) {
            for (int col = 0; col < n; col++) {
                if (board[row][col] == 1) { queens.emplace_back(row, col); }
            }
        }
        check_equal(queens.size(), solved ? n : 0U,
                    fmt::format("queens on board {}", n));
        for (auto [row1, col1] : queens) {
            for (auto [row2, col2] : queens) {
                if (row1 == row2 && col1 == col2) { continue; }
                bool attack = row1 == row2 || col1 == col2 ||
                              abs(row1 - row2) == abs(col1 - col2);
                check_equal(attack, false, fmt::format("attack, n = {}", n));
            }
        }
    }
}

void demo() {
    // N-Queen Problem
    int n = 4;
    vector<vector<int>> board(n, vector<int>(n, 0));
    n_queen(board, n, 0);
    for (const auto& i : board) {
        for (auto j : i) {
            put(j, ' ');
        }
        print();
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
