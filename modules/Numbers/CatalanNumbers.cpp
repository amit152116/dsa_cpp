#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto catalan(int n) -> int {
    if (n <= 1) { return 1; }
    int ans = 0;
    for (int i = 0; i < n; i++) {
        ans += catalan(i) * catalan(n - i - 1);
    }
    return ans;
}

auto catalan2(int n) -> int {
    vector<int> ans(n + 1, 0);
    ans[0] = 1;
    ans[1] = 1;
    for (int i = 2; i <= n; i++) {
        for (int j = 0; j < i; j++) {
            ans[i] += ans[j] * ans[i - j - 1];
        }
        print(ans[i]);
    }
    return ans[n];
}

auto main() -> int {
    int n = 15;
    print(catalan(n));
    catalan2(n);
    return 0;
}