#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <chrono>
#include <ctime>
#include <vector>
using namespace std;
using namespace std::chrono;

auto solve_maze(int n, int m, int x, int y,
                vector<vector<long long int>>& memo) -> long long int {
    if (x > n || y > m) { return 0; }

    if (x == 0 || y == 0) {
        memo[x][y] = 1;
        return 1;
    }
    if (memo[x][y] != -1) { return memo[x][y]; }
    long long int count = 0;
    count +=
        solve_maze(n, m, x - 1, y, memo) + solve_maze(n, m, x, y - 1, memo);
    memo[x][y] = count;

    return count;
}

void self_check() {
    // The number of paths to (x, y) is the binomial coefficient C(x + y, x)
    for (int x = 0; x < 15; x++) {
        for (int y = 0; y < 15; y++) {
            long long int expected = 1;
            for (int i = 1; i <= x; i++) {
                expected = expected * (y + i) / i;
            }
            vector<vector<long long int>> memo(
                x + 1, vector<long long int>(y + 1, -1));
            check_equal(solve_maze(x + 1, y + 1, x, y, memo), expected,
                        fmt::format("paths to ({}, {})", x, y));
        }
    }
}

auto main() -> int {
    int n = 20;
    int m = 20;
    int x = n - 1;
    int y = m - 1;
    vector<vector<long long int>> memo(n, vector<long long int>(m, -1));
    auto start = high_resolution_clock::now();

    solve_maze(n, m, x, y, memo);

    auto end = high_resolution_clock::now();

    auto duration = duration_cast<microseconds>(end - start);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            printfmt("[{},{}] - {}\n", i, j, memo[i][j]);
        }
    }

    print("Time Taken :", duration.count(), "us");

    self_check();
    return check_result();
}
