#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto main() -> int {
    // your code goes here
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
    int t = 0;
    cin >> t;
    while (t--) {
        int n = 0;
        cin >> n;
        n--;
        unordered_set<int> st;

        for (int i = 1; i * i <= n; i++) {
            if (n % i == 0) {
                st.insert(n / i);
                st.insert(i);
            }
        }

        print(st.size());
    }
    return 0;
}