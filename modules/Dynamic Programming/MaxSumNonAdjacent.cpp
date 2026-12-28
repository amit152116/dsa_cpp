#include <bits/stdc++.h>

using namespace std;

namespace my {
int g_count = 0;
}  // namespace my

// https://leetcode.com/problems/maximum-sum-of-subsequence-with-non-adjacent-elements/description/

// -----------------------------------------  Recursion
// ----------------------------------------------------
auto max_sum(vector<int> arr, int idx, int n) -> int {
    if (idx >= n) { return 0; }

    int maxi = INT_MIN;

    for (int i = idx; i < n; i++) {
        int ans = max_sum(arr, i + 2, n);
        maxi = max(maxi, ans + arr[i]);
    }
    my::g_count++;
    return maxi;
}

// ----------------------------------------   Memoization
// ------------------------------------------------
auto max_sum_memo(vector<int> arr, int idx, int n, vector<int>& dp) -> int {
    if (idx >= n) { return 0; }
    my::g_count++;
    if (dp[idx] != -1) { return dp[idx]; }

    int maxi = INT_MIN;

    for (int i = idx; i < n; i++) {
        int ans = max_sum_memo(arr, i + 2, n, dp);
        maxi = max(maxi, ans + arr[i]);
    }
    dp[idx] = maxi;
    return maxi;
}

auto max_sum2(vector<int> arr, int n, vector<int>& dp) -> int {
    if (n < 0) { return 0; }
    if (n == 0) { return arr[0]; }
    my::g_count++;
    if (dp[n] != -1) { return dp[n]; }

    int incl = max_sum2(arr, n - 2, dp) + arr[n];
    int excl = max_sum2(arr, n - 1, dp) + 0;

    dp[n] = max(incl, excl);

    return dp[n];
}

// ------------------------------------------   Tabulation
// -------------------------------------------------
auto max_sum_tab(vector<int> arr, int n) -> int {
    my::g_count = 0;
    vector<int> dp = vector(n, 0);
    if (n == 1) { return arr[0]; }
    dp[0] = arr[0];
    dp[1] = arr[1];

    for (int i = 2; i < n; i++) {
        for (int j = i - 2; j >= 0; j--) {
            dp[i] = max(dp[j] + arr[i], dp[i]);
            my::g_count++;
        }
    }
    cout << "No. of loops :" << my::g_count << '\n';
    return max(dp[n - 1], dp[n - 2]);
}

auto max_sum_tab2(vector<int> arr, int n) -> int {
    my::g_count = 0;
    vector<int> dp = vector(n, 0);
    dp[0] = arr[0];

    for (int i = 1; i < n; i++) {
        int incl = (i >= 2 ? dp[i - 2] : 0) + arr[i];
        int excl = dp[i - 1];

        dp[i] = max(incl, excl);

        my::g_count++;
    }
    cout << "No. of loops :" << my::g_count << '\n';
    return dp[n - 1];
}

auto main() -> int {
    vector<int> arr = {3, 4};
    vector<int> arr2 = {82,  95, 75,  60, 113, 82, 85, 93,  87,
                        105, 76, 70,  60, 125, 98, 73, 120, 55,
                        80,  69, 115, 67, 78,  96, 89, 106};
    int ans = max_sum(arr, 0, arr.size());
    cout << ans << '\n';
    cout << "no. of recursion call : " << my::g_count << '\n';

    my::g_count = 0;

    // -------------------------
    vector<int> dp = vector(arr.size(), -1);

    cout << max_sum_memo(arr, 0, arr.size(), dp) << '\n';
    cout << "no. of recursion call : " << my::g_count << '\n';

    my::g_count = 0;

    vector<int> dp2 = vector(arr.size(), -1);

    cout << max_sum2(arr, arr.size() - 1, dp2) << '\n';
    cout << "no. of recursion call : " << my::g_count << '\n';

    cout << max_sum_tab(arr, arr.size()) << '\n';

    cout << max_sum_tab2(arr, arr.size()) << '\n';

    return 0;
}
