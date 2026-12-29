// Fewest coins that add up to a sum.
// Idea: the best for a sum is one coin plus the best for the rest.
// Time: O(sum * coins), space: O(sum)

#include "utils/check.hpp"
#include "utils/dp_table.hpp"
#include "utils/logger.hpp"
#include "utils/recursion.hpp"

#include <bits/stdc++.h>

#include <ctime>
using namespace std;

// ----------------------------------------------       Plain recursion
// ----------------------------------------------
// Solves the same sums again and again: O(coins^sum) calls
auto min_coin_plain(int sum, const vector<int>& coins) -> int {
    TRACE_CALL(sum);
    if (sum == 0) { return TRACE_RETURN(0); }
    if (sum < 0) { return TRACE_RETURN(INT_MAX); }
    int mini = INT_MAX;
    for (int coin : coins) {
        int ans = min_coin_plain(sum - coin, coins);
        if (ans != INT_MAX) { mini = min(mini, 1 + ans); }
    }
    return TRACE_RETURN(mini);
}

// ----------------------------------------------       Memoization
// ----------------------------------------------
auto min_coin(int sum, vector<int>& coins, vector<int>& dp) -> int {
    TRACE_CALL(sum);
    if (sum == 0) {
        dp[sum] = 0;
        return TRACE_RETURN(0);
    }
    if (sum < 0) { return TRACE_RETURN(INT_MAX); }
    if (dp[sum] != -1) { return TRACE_RETURN(dp[sum]); }
    int mini = INT_MAX;
    for (auto it : coins) {
        int ans = min_coin(sum - it, coins, dp);
        if (ans != INT_MAX) { mini = min(mini, 1 + ans); }
    }
    dp[sum] = mini;  // also if it is impossible, to not try it again

    return TRACE_RETURN(mini);
}

// -----------------------------------------------      Tabulation
// ------------------------------------------------
auto min_coin_tab(int sum, const vector<int>& coins) -> int {
    Table<int> dp(sum + 1, INT_MAX);
    dp[0] = 0;
    for (int i = 1; i <= sum; i++) {
        for (int coin : coins) {
            if (i - coin < 0 || dp[i - coin] == INT_MAX) { continue; }
            dp[i] = min(dp[i], 1 + dp[i - coin]);
        }
    }
    return dp[sum].value;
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
    // Memoization saves most of the calls
    vector<int> small_coins = {1, 2, 5};
    vector<int> memo(7, -1);
    auto plain = record_calls([&] { min_coin_plain(6, small_coins); });
    auto memoized = record_calls([&] { min_coin(6, small_coins, memo); });
    check_equal(plain.total(), 64U, "plain calls");
    check_equal(memoized.total(), 19U, "memoized calls");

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
            if (sum <= 15) {
                check_equal(min_coin_plain(sum, coins), expected,
                            name + " (plain)");
            }
        }
    }
}

void demo() {
    // The same problem without memoization, with it, and as a table. q goes on.
    vector<int> small_coins = {1, 2, 5};
    vector<int> memo(7, -1);
    print("Plain recursion:");
    replay_calls([&] { min_coin_plain(6, small_coins); });

    print("\n\n", "Memoization:");
    replay_calls([&] { min_coin(6, small_coins, memo); });

    print("\n\n", "Tabulation:");
    replay_table([&] { min_coin_tab(6, small_coins); });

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
