#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto main() -> int {
    // your code goes here
    int t = input<int>();
    while (t--) {
        int n = input<int>();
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