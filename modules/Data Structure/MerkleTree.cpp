#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

class TrieNode {
  private:

    [[nodiscard]] auto hash_code() const -> uint64_t {
        uint64_t prime = 61;
        uint64_t mod = 1e9 + 9;
        uint64_t power = 1;
        uint64_t hash = 0;
        uint64_t number = val;

        while (number) {
            auto unit = number % 2;
            number = number / 2;
            hash = (hash + power * unit) % mod;
            power = (power * prime) % mod;
        }

        if (left) { number = left->curr_hash; }
        while (number) {
            auto unit = number % 10;
            number = number / 10;
            hash = (hash + power * unit) % mod;
            power = (power * prime) % mod;
        }

        if (right) { number = right->curr_hash; }
        while (number) {
            auto unit = number % 10;
            number = number / 10;
            hash = (hash + power * unit) % mod;
            power = (power * prime) % mod;
        }
        return hash;
    }

  public:

    uint64_t curr_hash{}, left_hash{}, right_hash{};
    TrieNode *left, *right;
    int val;

    explicit TrieNode(int value, TrieNode* p_left = nullptr,
                      TrieNode* p_right = nullptr)
        : left(p_left), right(p_right), val(value) {
        // hash_code() reads the members above, so it must run after they are
        // set
        curr_hash = hash_code();
    }

    // A node owns its children
    ~TrieNode() {
        delete left;
        delete right;
    }

    TrieNode(const TrieNode&) = delete;
    auto operator=(const TrieNode&) -> TrieNode& = delete;
};

auto main() -> int {
    auto* left = new TrieNode(3968306);

    print(left->val);
    print(left->curr_hash);
    auto* right = new TrieNode(10);
    print(right->val);
    print(right->curr_hash);
    auto* root = new TrieNode(11, left, right);
    print(root->val);
    print(root->curr_hash);
    delete root;
    return 0;
}
