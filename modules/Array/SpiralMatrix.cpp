// Visits a matrix in a spiral, from the outside in.
// Idea: walk along the four borders, then move each border inwards.
// Time: O(n * m), space: O(1) without the result

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto spiral_order(const vector<vector<int>>& matrix) -> vector<int> {
    vector<int> order;
    int n = matrix.size();
    int m = matrix[0].size();

    int row_start = 0;
    int row_end = n - 1;
    int col_start = 0;
    int col_end = m - 1;

    while (row_start <= row_end && col_start <= col_end) {
        for (int i = col_start; i <= col_end; i++) {
            order.push_back(matrix[row_start][i]);
        }
        row_start++;
        for (int i = row_start; i <= row_end; i++) {
            order.push_back(matrix[i][col_end]);
        }
        col_end--;
        // The row or column left over may already be used up
        if (row_start > row_end || col_start > col_end) { break; }
        for (int i = col_end; i >= col_start; i--) {
            order.push_back(matrix[row_end][i]);
        }
        row_end--;
        for (int i = row_end; i >= row_start; i--) {
            order.push_back(matrix[i][col_start]);
        }
        col_start++;
    }
    return order;
}

// Walks one step at a time and turns right at the border or a visited cell
auto brute_force(const vector<vector<int>>& matrix) -> vector<int> {
    int n = matrix.size();
    int m = matrix[0].size();
    vector<vector<bool>> visited(n, vector<bool>(m));
    const vector<pair<int, int>> directions = {
        {0,  1 },
        {1,  0 },
        {0,  -1},
        {-1, 0 }
    };
    vector<int> order;
    int row = 0;
    int col = 0;
    int turn = 0;
    while (static_cast<int>(order.size()) < n * m) {
        order.push_back(matrix[row][col]);
        visited[row][col] = true;
        for (int tries = 0; tries < 4; tries++) {
            int next_row = row + directions[turn].first;
            int next_col = col + directions[turn].second;
            if (next_row >= 0 && next_row < n && next_col >= 0 &&
                next_col < m && !visited[next_row][next_col]) {
                row = next_row;
                col = next_col;
                break;
            }
            turn = (turn + 1) % 4;
        }
    }
    return order;
}

void self_check() {
    for (int n = 1; n <= 6; n++) {
        for (int m = 1; m <= 6; m++) {
            vector<vector<int>> matrix(n, vector<int>(m));
            for (int i = 0; i < n * m; i++) {
                matrix[i / m][i % m] = i + 1;
            }
            check_equal(spiral_order(matrix), brute_force(matrix),
                        fmt::format("{} x {} matrix", n, m));
        }
    }
}

void demo() {
    vector<vector<int>> matrix = {
        {1, 2,  3,  4 },
        {5, 6,  7,  8 },
        {9, 10, 11, 12}
    };

    for (int num : spiral_order(matrix)) {
        put(num, "  ");
    }
    print();
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
