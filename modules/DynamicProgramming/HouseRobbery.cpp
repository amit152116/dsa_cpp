// Largest sum of houses on a circle without robbing two neighbors.
// Idea: the first and last house are neighbors, so solve the row without the
// first and without the last house, and take the better one.
// Time: O(n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

using namespace std;

// Ciruclar array house robbery
auto solve(vector<int> nums, int start, int n) -> int {
    vector<int> dp = vector(n, 0);
    dp[start] = nums[start];
    for (int i = start + 1; i < n; i++) {
        int incl = nums[i];
        if (i - 2 >= 0) { incl += dp[i - 2]; }
        int excl = dp[i - 1];

        dp[i] = max(incl, excl);
    }

    return dp[n - 1];
}

auto rob(vector<int>& nums) -> int {
    int n = nums.size();
    if (n == 0) { return 0; }
    if (n == 1) { return nums[0]; }
    return max(solve(nums, 0, n - 1), solve(nums, 1, n));
}

// Tries every set of houses in which no two are neighbors on the circle
auto brute_force(const vector<int>& nums) -> int {
    int n = nums.size();
    int best = 0;
    for (int houses = 0; houses < 1 << n; houses++) {
        int sum = 0;
        bool valid = true;
        for (int i = 0; i < n; i++) {
            if ((houses >> i & 1) == 0) { continue; }
            sum += nums[i];
            if (n > 1 && (houses >> (i + 1) % n & 1) != 0) { valid = false; }
        }
        if (valid) { best = max(best, sum); }
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        vector<int> nums(generator() % 9);
        for (auto& num : nums) {
            num = generator() % 20;
        }
        check_equal(rob(nums), brute_force(nums), fmt::format("rob {}", nums));
    }
}

void demo() {
    vector<int> nums = {2, 7, 9, 3, 1};
    print("Houses:", nums, "Max:", rob(nums));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
