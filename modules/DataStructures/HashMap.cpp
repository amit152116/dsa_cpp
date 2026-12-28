// Hash map with separate chaining.
// Idea: the hash code selects a bucket, and each bucket is a linked list.
// Time: O(1) on average, O(n) in the worst case, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <map>
#include <random>
#include <string>
#include <vector>

using namespace std;

/*
    There are two methods for handling collision for hashing.
        1. Separate Chaining
        2. Open Addressing

    In Open Addressing, the size of the table must be greater than or equal to
   the total number of keys.
        https://www.geeksforgeeks.org/open-addressing-collision-handling-technique-in-hashing/
*/

// Time Complexity of Insertion/Deletion/Get = O(1+α)
// Where 	α = Avg. no of element in each slot = no of elements/capacity
template <typename T, typename V>
struct Node {
    T key;
    V val;
    Node* next;

    Node(T key, V val) : next(nullptr) {
        this->key = key;
        this->val = val;
    }
};

template <typename T, typename V>
class HashMap {
  private:

    vector<Node<T, V>*> arr_;
    int capacity_{};

  public:

    explicit HashMap(int capacity) {
        this->capacity_ = capacity;
        arr_.resize(capacity);
        for (auto& node : arr_) {
            node = new Node(T(), V());  // dummy head
        }
    }

    ~HashMap() {
        for (auto node : arr_) {
            while (node) {
                auto next = node->next;
                delete node;
                node = next;
            }
        }
    }

    HashMap(const HashMap&) = delete;
    auto operator=(const HashMap&) -> HashMap& = delete;

    auto get(T key) -> V {
        auto node = arr_[hash_code(key)]->next;
        while (node && node->key != key) {
            node = node->next;
        }
        if (!node) { return V(); }
        return node->val;
    }

    void put(T key, V val) {
        auto node = arr_[hash_code(key)];
        while (node->next) {
            if (node->next->key == key) {
                node->next->val = val;
                return;
            }
            node = node->next;
        }
        node->next = new Node(key, val);
    }

    void remove(T key) {
        auto node = arr_[hash_code(key)];
        while (node->next) {
            if (node->next->key == key) {
                auto del_element = node->next;
                node->next = node->next->next;
                delete del_element;
                return;
            }
            node = node->next;
        }
    }

    auto hash_code(int val) -> int {
        int hash_val = val % capacity_;
        return hash_val < 0 ? hash_val + capacity_ : hash_val;
    }

    auto hash_code(const string& str) -> int {
        static const int prime = 53;

        long long hash_val = 0;
        long long power = 1;
        for (auto ch : str) {
            int val = ch - 'a' + 1;
            hash_val = (hash_val + val * power) % capacity_;
            power = (power * prime) % capacity_;
        }
        // Characters before 'a' (like capital letters) can make it negative
        return hash_val < 0 ? hash_val + capacity_ : hash_val;
    }
};

void self_check() {
    HashMap<int, int> numbers(7);  // small, to force collisions
    HashMap<string, int> words(7);
    map<int, int> expected;
    mt19937 generator(42);
    for (int i = 0; i < 20000; i++) {
        int key = static_cast<int>(generator() % 60) - 30;
        string word = "Key" + to_string(key);
        if (generator() % 3 == 0) {
            numbers.remove(key);
            words.remove(word);
            expected.erase(key);
        } else {
            numbers.put(key, i);
            words.put(word, i);
            expected[key] = i;
        }
        int probe = static_cast<int>(generator() % 60) - 30;
        int value = expected.contains(probe) ? expected[probe] : 0;
        check_equal(numbers.get(probe), value, "HashMap<int, int>::get");
        check_equal(words.get("Key" + to_string(probe)), value,
                    "HashMap<string, int>::get");
    }
}

void demo() {
    HashMap<int, string> mp(1000);
    mp.put(1, "1");
    mp.put(1001, "1001");
    ::print(mp.get(1));
    mp.put(1, "amit");
    ::print(mp.get(1));
    ::print(mp.get(1001));
    mp.remove(1);
    mp.remove(1001);
    ::print(mp.get(1));

    mp.put(2, "akhil");
    ::print(mp.get(1), mp.get(2));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
