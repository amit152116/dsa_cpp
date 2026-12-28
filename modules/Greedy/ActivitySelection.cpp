#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto main() -> int {
    vector<vector<int>> arr = {
        {10, 20},
        {12, 15},
        {20, 30}
    };

    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;

    for (auto i : arr) {
        pq.emplace(i[1], i[0]);
    }
    int total = 0;
    int event = 0;
    while (!pq.empty()) {
        int start = pq.top().second;
        int end = pq.top().first;
        print(start, end);
        pq.pop();
        if (event <= start) {
            total++;
            event = end;
        }
    }
    print(total);
    return 0;
}