// Solves a 9x9 Sudoku.
// Idea: backtracking. Try every digit that fits into an empty cell, and undo it
// if the rest cannot be solved.
// Time: O(9^k) for k empty cells, space: O(k)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto safe(const vector<vector<int>>& arr, int x, int y, int num,
          int n) -> bool {
    for (int i = 0; i < n; i++) {
        if (arr[x][i] == num) { return false; }
        if (arr[i][y] == num) { return false; }
    }
    int row = x - x % 3;
    int col = y - y % 3;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (arr[i + row][j + col] == num) { return false; }
        }
    }
    return true;
}

auto solve_sudoku(vector<vector<int>>& arr, int n) -> bool {
    int row = -1;
    int col = -1;
    bool full = true;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (arr[i][j] == 0) {
                row = i;
                col = j;
                full = false;
            }
        }
        if (!full) { break; }
    }
    if (full) { return true; }

    for (int i = 1; i <= n; i++) {
        if (safe(arr, row, col, i, n)) {
            arr[row][col] = i;
            if (solve_sudoku(arr, n)) { return true; }
            arr[row][col] = 0;
        }
    }
    return false;
}

// True if every row, column and 3x3 box contains 1 to 9
auto is_solved(const vector<vector<int>>& arr) -> bool {
    const set<int> digits = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    for (int i = 0; i < 9; i++) {
        set<int> row;
        set<int> col;
        set<int> box;
        for (int j = 0; j < 9; j++) {
            row.insert(arr[i][j]);
            col.insert(arr[j][i]);
            box.insert(arr[i / 3 * 3 + j / 3][i % 3 * 3 + j % 3]);
        }
        if (row != digits || col != digits || box != digits) { return false; }
    }
    return true;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 50; i++) {
        // Take a solved grid, rename the digits and clear some cells
        vector<int> names = {1, 2, 3, 4, 5, 6, 7, 8, 9};
        shuffle(names.begin(), names.end(), generator);
        vector<vector<int>> puzzle(9, vector<int>(9));
        for (int row = 0; row < 9; row++) {
            for (int col = 0; col < 9; col++) {
                puzzle[row][col] = names[(row * 3 + row / 3 + col) % 9];
            }
        }
        check_equal(is_solved(puzzle), true, "generated grid");
        for (int j = 0; j < 45; j++) {
            puzzle[generator() % 9][generator() % 9] = 0;
        }

        auto solution = puzzle;
        check_equal(solve_sudoku(solution, 9), true, "has a solution");
        check_equal(is_solved(solution), true, "solution is valid");
        for (int row = 0; row < 9; row++) {
            for (int col = 0; col < 9; col++) {
                if (puzzle[row][col] == 0) { continue; }
                check_equal(solution[row][col], puzzle[row][col],
                            "given digits stay");
            }
        }
    }

    // The first cell needs a 9, but its column already has one
    vector<vector<int>> impossible(9, vector<int>(9, 0));
    impossible[0] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    impossible[5][0] = 9;
    check_equal(solve_sudoku(impossible, 9), false, "impossible puzzle");
}

void demo() {
    // Sudoku Solving Problem
    vector<vector<int>> arr = {
        {3, 0, 6, 5, 0, 8, 4, 0, 0},
        {5, 2, 0, 0, 0, 0, 0, 0, 0},
        {0, 8, 7, 0, 0, 0, 0, 3, 1},
        {0, 0, 3, 0, 1, 0, 0, 8, 0},
        {9, 0, 0, 8, 6, 3, 0, 0, 5},
        {0, 5, 0, 0, 9, 0, 6, 0, 0},
        {1, 3, 0, 0, 0, 0, 2, 5, 0},
        {0, 0, 0, 0, 0, 0, 0, 7, 4},
        {0, 0, 5, 2, 0, 6, 3, 0, 0}
    };

    if (!solve_sudoku(arr, arr.size())) { print("\nThere is no Solution."); }

    for (int i = 0; i < 9; i++) {
        if (i % 3 == 0) { print(); }
        for (int j = 0; j < 9; j++) {
            if (j % 3 == 0) { put('\t'); }
            put(arr[i][j], ' ');
        }
        print();
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
