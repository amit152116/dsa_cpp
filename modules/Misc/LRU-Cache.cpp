#include <bits/stdc++.h>
using namespace std;

/*
    LRU Cache
    - list keeps entries ordered from most to least recently used
    - map gives O(1) access to an entry's position in the list
    Time Complexity: O(1) for get and put
    Space Complexity: O(capacity)
*/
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

auto main() -> int {
    LruCache cache(2);
    cache.put(1, 1);
    cache.put(2, 2);
    cout << cache.get(1) << '\n';  // 1
    cache.put(3, 3);               // evicts key 2
    cout << cache.get(2) << '\n';  // -1
    cache.put(4, 4);               // evicts key 1
    cout << cache.get(1) << '\n';  // -1
    cout << cache.get(3) << '\n';  // 3
    cout << cache.get(4) << '\n';  // 4
    return 0;
}
