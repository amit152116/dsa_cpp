// Fewest coins that add up to a sum.
// Idea: the best for a sum is one coin plus the best for the rest.
// Time: O(sum * coins), space: O(sum)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

#include <ctime>
using namespace std;

// ----------------------------------------------       Memoization
// ----------------------------------------------
auto min_coin(int sum, vector<int>& coins, vector<int>& dp) -> int {
    if (sum == 0) {
        dp[sum] = 0;
        return 0;
    }
    if (sum < 0) { return INT_MAX; }
    if (dp[sum] != -1) { return dp[sum]; }
    int mini = INT_MAX;
    for (auto it : coins) {
        int ans = min_coin(sum - it, coins, dp);
        if (ans != INT_MAX) { mini = min(mini, 1 + ans); }
    }
    dp[sum] = mini;  // also if it is impossible, to not try it again

    return mini;
}

// -----------------------------------------------      Tabulation
// ------------------------------------------------
auto min_coin_tab(int sum, const vector<int>& coins) -> int {
    vector<int> dp = vector(sum + 1, INT_MAX);
    dp[0] = 0;
    for (int i = 1; i <= sum; i++) {
        for (int coin : coins) {
            if (i - coin < 0 || dp[i - coin] == INT_MAX) { continue; }
            dp[i] = min(dp[i], 1 + dp[i - coin]);
        }
    }
    return dp[sum];
}

// Breadth-first search: how many coins until sum is reached
auto brute_force(int sum, const vector<int>& coins) -> int {
    set<int> sums = {0};
    for (int count = 0; !sums.empty(); count++) {
        if (sums.contains(sum)) { return count; }
        set<int> next;
        for (int reached : sums) {
            for (int coin : coins) {
                if (reached + coin <= sum) { next.insert(reached + coin); }
            }
        }
        sums = next;
    }
    return INT_MAX;
}

void self_check() {
    vector<vector<int>> coin_sets = {
        {1, 2, 5},
        {3, 43},
        {2},
        {1, 3, 4},
        {4, 6, 8, 10},
        {7, 11}
    };
    for (auto& coins : coin_sets) {
        for (int sum = 0; sum <= 120; sum++) {
            vector<int> dp(sum + 1, -1);
            int expected = brute_force(sum, coins);
            auto name = fmt::format("{} with {}", sum, coins);
            check_equal(min_coin(sum, coins, dp), expected, name);
            check_equal(min_coin_tab(sum, coins), expected, name + " (tab)");
        }
    }
}

void demo() {
    vector<int> coins = {3, 43};
    int sum = 100;

    vector<int> arr(sum + 1, -1);
    int ans = min_coin(sum, coins, arr);

    print(ans);

    print(min_coin_tab(sum, coins));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
