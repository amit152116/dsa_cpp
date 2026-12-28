// Fewest squares that add up to a number.
// Idea: try every square as the last one and use the best for the rest.
// Time: O(n * sqrt(n)), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Min no. of squares whose sum equal to given No.
auto min_square(int x, vector<int>& arr) -> int {
    if (arr[x] != INT_MAX) { return arr[x]; }

    for (int i = 1; i * i <= x; i++) {
        arr[x] = min(arr[x], 1 + min_square(x - i * i, arr));
    }
    return arr[x];
}

auto min_square_tab(int x) -> int {
    vector<int> arr(x + 1, INT_MAX);
    arr[0] = 0;
    for (int i = 1; i * i <= x; i++) {
        for (int j = 0; i * i + j <= x; j++) {
            if (arr[j] == INT_MAX) { continue; }
            arr[i * i + j] = min(arr[i * i + j], 1 + arr[j]);
        }
    }
    return arr[x];
}

// By Lagrange's theorem the answer is at most 4, so try 1, 2 and 3 squares
auto brute_force(int x) -> int {
    if (x == 0) { return 0; }
    int best = 4;
    for (int a = 0; a * a <= x; a++) {
        for (int b = 0; a * a + b * b <= x; b++) {
            for (int c = 0; a * a + b * b + c * c <= x; c++) {
                if (a * a + b * b + c * c != x) { continue; }
                best = min(best, (a > 0) + (b > 0) + (c > 0));
            }
        }
    }
    return best;
}

void self_check() {
    for (int x = 0; x <= 200; x++) {
        vector<int> arr(x + 1, INT_MAX);
        arr[0] = 0;
        int expected = brute_force(x);
        check_equal(min_square(x, arr), expected, fmt::format("{}", x));
        check_equal(min_square_tab(x), expected, fmt::format("{} (tab)", x));
    }
}

void demo() {
    int x = 51;
    vector<int> arr(x + 1, INT_MAX);
    arr[0] = 0;

    // Recursive Approach
    print(min_square(x, arr));

    // Iterative Approach
    print(min_square_tab(x));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
