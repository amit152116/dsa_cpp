#include "utils/logger.hpp"

#include <bits/stdc++.h>

#include <ctime>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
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
    if (mini != INT_MAX) { dp[sum] = mini; }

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

auto main() -> int {
    vector<int> coins = {3, 43};
    int sum = 100;

    vector<int> arr(sum + 1, -1);
    int ans = min_coin(sum, coins, arr);

    print(ans);

    print(min_coin_tab(sum, coins));

    return 0;
}
