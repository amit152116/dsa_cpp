// Node of a Merkle tree: its hash covers its value and both children.
// Idea: any change below a node changes the hash of the node, so comparing two
// roots compares two whole trees.
// Time: O(1) per node, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

class TrieNode {
  private:

    [[nodiscard]] auto hash_code() const -> uint64_t {
        uint64_t prime = 61;
        uint64_t mod = 1e9 + 9;
        uint64_t power = 1;
        uint64_t hash = 0;

        auto add_digit = [&](uint64_t digit) {
            hash = (hash + power * digit) % mod;
            power = (power * prime) % mod;
        };
        // Starts with a marker that is not a digit. Without it, a node with
        // only a left child would have the same hash as one with only a right
        // child.
        auto add_child = [&](const TrieNode* p_child) {
            add_digit(p_child ? 11 : 12);
            if (!p_child) { return; }
            for (uint64_t n = p_child->curr_hash; n > 0; n /= 10) {
                add_digit(n % 10);
            }
        };

        for (uint64_t n = val; n > 0; n /= 2) {
            add_digit(n % 2);
        }
        add_child(left);
        add_child(right);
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

// Builds a full tree above the leaves and returns the hash of its root
auto root_hash(const vector<int>& leaves) -> uint64_t {
    vector<TrieNode*> level;
    for (int leaf : leaves) {
        level.push_back(new TrieNode(leaf));
    }
    while (level.size() > 1) {
        vector<TrieNode*> next;
        for (size_t i = 0; i < level.size(); i += 2) {
            next.push_back(new TrieNode(0, level[i], level[i + 1]));
        }
        level = next;
    }
    uint64_t hash = level[0]->curr_hash;
    delete level[0];
    return hash;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int val = generator() % 1000;
        int child = generator() % 1000;
        TrieNode only_left(val, new TrieNode(child), nullptr);
        TrieNode only_right(val, nullptr, new TrieNode(child));
        TrieNode leaf(val);
        check_equal(only_left.curr_hash != only_right.curr_hash, true,
                    fmt::format("left or right child: {}, {}", val, child));
        check_equal(only_left.curr_hash != leaf.curr_hash, true,
                    fmt::format("child or no child: {}, {}", val, child));

        vector<int> leaves(8);
        for (auto& leaf : leaves) {
            leaf = 1 + generator() % 1000000;
        }
        auto hash = root_hash(leaves);
        check_equal(root_hash(leaves), hash, "same leaves, same hash");

        auto changed = leaves;
        changed[generator() % 8]++;
        check_equal(root_hash(changed) != hash, true,
                    fmt::format("changed leaf: {}", changed));
        swap(leaves[0], leaves[7]);
        check_equal(root_hash(leaves) != hash, true,
                    fmt::format("swapped leaves: {}", leaves));
    }
}

void demo() {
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
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
