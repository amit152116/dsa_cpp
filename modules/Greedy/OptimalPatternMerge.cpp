#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto main() -> int {
    vector<int> arr = {1, 5, 6, 2, 9, 8};
    priority_queue<int, vector<int>, greater<>> st;

    for (auto i : arr) {
        st.push(i);
    }

    int sum = 0;
    int time = 0;
    while (st.size() != 1) {
        int first = st.top();
        st.pop();
        int second = st.top();
        st.pop();
        time = first + second;
        sum += time;
        st.push(time);
    }
    print(sum);
    print(time);
    return 0;
}