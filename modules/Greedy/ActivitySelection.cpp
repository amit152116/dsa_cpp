// Largest set of activities that do not overlap.
// Idea: greedy, always take the activity that ends first.
// Time: O(n log n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

using Activity = pair<int, int>;  // {start, end}

// Selects as many activities as possible that do not overlap: always take the
// one that ends first
auto select_activities(const vector<Activity>& activities) -> vector<Activity> {
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
    for (auto [start, end] : activities) {
        pq.emplace(end, start);
    }
    vector<Activity> selected;
    int event = INT_MIN;  // end of the last selected activity
    while (!pq.empty()) {
        auto [end, start] = pq.top();
        pq.pop();
        if (event <= start) {
            selected.emplace_back(start, end);
            event = end;
        }
    }
    return selected;
}

auto overlap(const Activity& a, const Activity& b) -> bool {
    return a.first < b.second && b.first < a.second;
}

auto any_overlap(const vector<Activity>& activities) -> bool {
    for (size_t i = 0; i < activities.size(); i++) {
        for (size_t j = 0; j < i; j++) {
            if (overlap(activities[i], activities[j])) { return true; }
        }
    }
    return false;
}

// Tries every subset
auto brute_force(const vector<Activity>& activities) -> size_t {
    size_t best = 0;
    for (int subset = 0; subset < 1 << activities.size(); subset++) {
        vector<Activity> chosen;
        for (size_t i = 0; i < activities.size(); i++) {
            if ((subset >> i & 1) != 0) { chosen.push_back(activities[i]); }
        }
        if (!any_overlap(chosen)) { best = max(best, chosen.size()); }
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        vector<Activity> activities(generator() % 8);
        for (auto& [start, end] : activities) {
            start = static_cast<int>(generator() % 20) - 10;
            end = start + 1 + static_cast<int>(generator() % 8);
        }
        auto selected = select_activities(activities);
        auto name = fmt::format("activities {}", activities);
        check_equal(selected.size(), brute_force(activities), name);
        check_equal(any_overlap(selected), false, "overlap in " + name);
    }
}

void demo() {
    auto selected = select_activities({
        {10, 20},
        {12, 15},
        {20, 30}
    });
    for (auto [start, end] : selected) {
        print(start, end);
    }
    print(selected.size());
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
