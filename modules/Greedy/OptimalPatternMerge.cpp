// Cheapest order to merge files into one.
// Idea: greedy, always merge the two smallest files.
// Time: O(n log n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Merging two files costs the sum of their sizes. Returns the lowest cost to
// merge all files into one: always merge the two smallest.
auto optimal_merge_cost(const vector<int>& sizes) -> int {
    priority_queue<int, vector<int>, greater<>> st(sizes.begin(), sizes.end());
    int sum = 0;
    while (st.size() > 1) {
        int first = st.top();
        st.pop();
        int second = st.top();
        st.pop();
        sum += first + second;
        st.push(first + second);
    }
    return sum;
}

// Tries every pair of files in every step
auto brute_force(const vector<int>& sizes) -> int {
    if (sizes.size() < 2) { return 0; }
    int best = INT_MAX;
    for (size_t i = 0; i < sizes.size(); i++) {
        for (size_t j = 0; j < i; j++) {
            auto rest = sizes;
            rest.erase(rest.begin() + i);
            rest[j] += sizes[i];
            best = min(best, rest[j] + brute_force(rest));
        }
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 300; i++) {
        vector<int> sizes(generator() % 6);
        for (auto& size : sizes) {
            size = 1 + generator() % 20;
        }
        check_equal(optimal_merge_cost(sizes), brute_force(sizes),
                    fmt::format("merge {}", sizes));
    }
}

void demo() {
    vector<int> arr = {1, 5, 6, 2, 9, 8};
    print(optimal_merge_cost(arr));
    print(accumulate(arr.begin(), arr.end(), 0));  // size of the merged file
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
