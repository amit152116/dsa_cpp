// Catalan numbers, for example the number of binary search trees with n keys.
// Idea: choose the root. C(n) is the sum of C(i) * C(n - i - 1).
// Time: O(n^2) with a table, exponential recursively, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto catalan(int n) -> long long {
    if (n <= 1) { return 1; }
    long long ans = 0;
    for (int i = 0; i < n; i++) {
        ans += catalan(i) * catalan(n - i - 1);
    }
    return ans;
}

// Returns the Catalan numbers 0 to n. They fit into a long long up to n = 35.
auto catalan2(int n) -> vector<long long> {
    vector<long long> ans(n + 1, 0);
    ans[0] = 1;
    for (int i = 1; i <= n; i++) {
        for (int j = 0; j < i; j++) {
            ans[i] += ans[j] * ans[i - j - 1];
        }
    }
    return ans;
}

void self_check() {
    // C(n + 1) = C(n) * 2 * (2n + 1) / (n + 2)
    __int128 expected = 1;
    auto numbers = catalan2(35);
    for (int n = 0; n <= 35; n++) {
        auto value = static_cast<long long>(expected);
        check_equal(numbers[n], value, fmt::format("catalan2({})", n));
        if (n <= 12) {
            check_equal(catalan(n), value, fmt::format("catalan({})", n));
        }
        expected = expected * 2 * (2 * n + 1) / (n + 2);
    }
    check_equal(catalan2(0).size(), 1U, "catalan2(0)");
}

void demo() {
    int n = 15;
    print(catalan(n));
    print(fmt::join(catalan2(n), " "));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
