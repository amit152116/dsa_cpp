// Groups equal strings.
// Idea: sort by hash code, so that equal strings end up next to each other.
// Time: O(total characters + n log n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

using namespace std;

auto hash_code(const string& str) -> uint64_t {
    static const uint64_t prime = 31;
    static const uint64_t mod = 1e9 + 9;

    uint64_t power = 1;
    uint64_t hash = 0;
    for (auto ch : str) {
        uint64_t val = ch - 'a' + 1;
        hash = (hash + val * power) % mod;
        power = (power * prime) % mod;
    }
    return hash;
}

// Returns groups of indices whose strings have the same hash
auto group_duplicates(const vector<string>& arr) -> vector<vector<int>> {
    vector<pair<uint64_t, int>> hash;
    for (size_t i = 0; i < arr.size(); i++) {
        hash.emplace_back(hash_code(arr[i]), i);
    }
    sort(hash.begin(), hash.end());

    vector<vector<int>> groups;
    for (size_t i = 0; i < hash.size(); i++) {
        if (i == 0 || hash[i].first != hash[i - 1].first) {
            groups.emplace_back();
        }
        groups.back().push_back(hash[i].second);
    }
    return groups;
}

void self_check() {
    mt19937 generator(42);
    for (int size = 0; size <= 100; size++) {
        vector<string> arr(size);
        map<string, vector<int>> positions;
        for (int i = 0; i < size; i++) {
            int length = 1 + generator() % 3;
            for (int j = 0; j < length; j++) {
                arr[i] += static_cast<char>('a' + generator() % 3);
            }
            positions[arr[i]].push_back(i);
        }
        vector<vector<int>> expected;
        for (const auto& it : positions) {
            expected.push_back(it.second);
        }
        auto actual = group_duplicates(arr);
        sort(actual.begin(), actual.end());
        sort(expected.begin(), expected.end());
        check_equal(actual, expected, fmt::format("groups of {}", arr));
    }
}

void demo() {
    vector<string> arr = {"deshbhagat", "amit",  "akhil", "ajay",
                          "amit",       "vikas", "ankit", "nikhil",
                          "anki",       "nikhl", "akhil", "jay"};
    for (const auto& group : group_duplicates(arr)) {
        print(arr[group[0]], "x", group.size());
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
