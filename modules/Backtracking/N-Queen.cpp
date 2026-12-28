#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto is_safe(vector<vector<int>> board, int row, int col, int n) -> bool {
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

auto main() -> int {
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

    return 0;
}
