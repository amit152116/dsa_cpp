// Hash set with separate chaining.
// Idea: the hash code selects a bucket, and each bucket is a linked list.
// Time: O(1) on average, O(n) in the worst case, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <random>
#include <set>
#include <string>
#include <vector>

using namespace std;

template <typename T>
struct Node {
    T val;
    Node* next;

    explicit Node(T val) : next(nullptr) { this->val = val; }
};

template <typename T>
class HashTable {
  private:

    vector<Node<T>*> arr_;
    int capacity_{};

  public:

    explicit HashTable(int capacity) {
        this->capacity_ = capacity;
        arr_.resize(capacity);
        for (auto& node : arr_) {
            node = new Node(T());  // dummy head
        }
    }

    ~HashTable() {
        for (auto node : arr_) {
            while (node) {
                auto next = node->next;
                delete node;
                node = next;
            }
        }
    }

    HashTable(const HashTable&) = delete;
    auto operator=(const HashTable&) -> HashTable& = delete;

    void push(T val) {
        auto node = arr_[hash_code(val)];
        while (node->next) {
            if (node->next->val == val) { return; }
            node = node->next;
        }
        node->next = new Node(val);
    }

    void pop(T val) {
        auto node = arr_[hash_code(val)];
        while (node->next && node->next->val != val) {
            node = node->next;
        }
        if (!node->next) { return; }
        auto del_element = node->next;
        node->next = node->next->next;
        delete del_element;
    }

    auto contain(T val) -> bool {
        auto node = arr_[hash_code(val)]->next;

        while (node) {
            if (node->val == val) { return true; }
            node = node->next;
        }
        return false;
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
    HashTable<int> numbers(7);  // small, to force collisions
    HashTable<string> words(7);
    set<int> expected;
    mt19937 generator(42);
    for (int i = 0; i < 20000; i++) {
        int val = static_cast<int>(generator() % 60) - 30;
        if (generator() % 2 == 0) {
            numbers.pop(val);
            words.pop("Key" + to_string(val));
            expected.erase(val);
        } else {
            numbers.push(val);
            words.push("Key" + to_string(val));
            expected.insert(val);
        }
        int probe = static_cast<int>(generator() % 60) - 30;
        check_equal(numbers.contain(probe), expected.contains(probe),
                    "HashTable<int>::contain");
        check_equal(words.contain("Key" + to_string(probe)),
                    expected.contains(probe), "HashTable<string>::contain");
    }
}

void demo() {
    HashTable<string> set(1000);

    vector<string> words = {"amit",   "akhil",   "ajay", "cpp",
                            "python", "flutter", "java", "experiment"};
    for (const auto& word : words) {
        print(set.hash_code(word));
        set.push(word);
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
