#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto main() -> int {
    vector<vector<int>> matrix = {
        {1, 2,  3,  4 },
        {5, 6,  7,  8 },
        {9, 10, 11, 12}
    };

    int n = matrix.size();
    int m = matrix[0].size();

    int row_start = 0;
    int row_end = n - 1;
    int col_start = 0;
    int col_end = m - 1;

    while (row_start <= row_end && col_start <= col_end) {
        for (int i = col_start; i <= col_end; i++) {
            cout << matrix[row_start][i] << "  ";
        }
        row_start++;
        for (int i = row_start; i <= row_end; i++) {
            cout << matrix[i][col_end] << "  ";
        }
        col_end--;
        for (int i = col_end; i >= col_start; i--) {
            cout << matrix[row_end][i] << "  ";
        }
        row_end--;
        for (int i = row_end; i >= row_start; i--) {
            cout << matrix[i][col_start] << "  ";
        }
        col_start++;
    }
    return 0;
}
