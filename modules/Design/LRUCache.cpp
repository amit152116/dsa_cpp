// Cache that drops the least recently used entry when it is full.
// Idea: a list keeps the entries from most to least recently used, and a map
// finds the position of a key in the list.
// Time: O(1) for get and put, space: O(capacity)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

class LruCache {
  private:

    size_t capacity_;
    list<pair<int, int>> entries_;  // {key, value}
    unordered_map<int, list<pair<int, int>>::iterator> index_;

  public:

    explicit LruCache(size_t capacity) : capacity_(capacity) {}

    // Returns -1 if the key is missing
    auto get(int key) -> int {
        auto it = index_.find(key);
        if (it == index_.end()) { return -1; }

        // Move to front without invalidating the stored iterator
        entries_.splice(entries_.begin(), entries_, it->second);
        return it->second->second;
    }

    void put(int key, int value) {
        if (capacity_ == 0) { return; }

        auto it = index_.find(key);
        if (it != index_.end()) {
            it->second->second = value;
            entries_.splice(entries_.begin(), entries_, it->second);
            return;
        }
        if (entries_.size() == capacity_) {
            index_.erase(entries_.back().first);
            entries_.pop_back();
        }
        entries_.emplace_front(key, value);
        index_[key] = entries_.begin();
    }
};

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 300; i++) {
        size_t capacity = generator() % 5;
        LruCache cache(capacity);
        vector<pair<int, int>> expected;  // least recently used first
        for (int j = 0; j < 100; j++) {
            int key = generator() % 8;
            auto it = find_if(expected.begin(), expected.end(),
                              [key](const auto& e) { return e.first == key; });
            int value = it == expected.end() ? -1 : it->second;
            if (it != expected.end()) { expected.erase(it); }
            if (generator() % 2 == 0) {
                check_equal(cache.get(key), value,
                            fmt::format("get {}, capacity {}", key, capacity));
                if (value != -1) { expected.emplace_back(key, value); }
            } else {
                cache.put(key, j);
                expected.emplace_back(key, j);
                if (expected.size() > capacity) {
                    expected.erase(expected.begin());
                }
            }
        }
    }
}

void demo() {
    LruCache cache(2);
    cache.put(1, 1);
    cache.put(2, 2);
    ::print(cache.get(1));  // 1
    cache.put(3, 3);        // evicts key 2
    ::print(cache.get(2));  // -1
    cache.put(4, 4);        // evicts key 1
    ::print(cache.get(1));  // -1
    ::print(cache.get(3));  // 3
    ::print(cache.get(4));  // 4
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
