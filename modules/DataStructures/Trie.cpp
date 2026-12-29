// Prefix tree: insert, search and delete words.
// Idea: every edge is one letter, so words share their common prefixes.
// Time: O(L) per operation for word length L, space: O(total characters)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

using namespace std;

struct TrieNode {
    char data;
    bool is_terminal{false};
    array<unique_ptr<TrieNode>, 26> children;  // frees all nodes below

    explicit TrieNode(char ch) : data(ch) {}
};

void dfs(const TrieNode* p_root) {
    if (!p_root) { return; }

    print(p_root->data, p_root->is_terminal ? 1 : 0);

    for (const auto& child : p_root->children) {
        dfs(child.get());
    }
}

void insert(TrieNode& root, const string& word) {
    if (word.empty()) {
        root.is_terminal = true;
        return;
    }

    auto& child = root.children[word[0] - 'a'];
    if (!child) { child = make_unique<TrieNode>(word[0]); }
    insert(*child, word.substr(1));
}

auto search(const TrieNode& root, const string& word) -> bool {
    if (word.empty()) { return root.is_terminal; }
    const auto& child = root.children[word[0] - 'a'];
    return child && search(*child, word.substr(1));
}

// Only removes the mark: the nodes stay, because other words may use them
void delete_word(TrieNode& root, const string& word) {
    if (word.empty()) {
        root.is_terminal = false;
        return;
    }
    auto& child = root.children[word[0] - 'a'];
    if (child) { delete_word(*child, word.substr(1)); }
}

void self_check() {
    TrieNode root('\0');
    set<string> expected;
    mt19937 generator(42);
    auto random_word = [&generator] {
        string word;
        int length = 1 + generator() % 5;
        for (int i = 0; i < length; i++) {
            word += static_cast<char>(generator() % 2 == 0 ? 'a' : 'z');
        }
        return word;
    };
    for (int i = 0; i < 20000; i++) {
        string word = random_word();
        if (generator() % 2 == 0) {
            insert(root, word);
            expected.insert(word);
        } else {
            delete_word(root, word);
            expected.erase(word);
        }
        string probe = random_word();
        check_equal(search(root, probe), expected.contains(probe),
                    "search for " + probe);
    }
}

void demo() {
    TrieNode root('\0');

    insert(root, "amit");
    insert(root, "kumar");
    insert(root, "akhil");
    insert(root, "akhilesh");
    dfs(&root);

    print(search(root, "ajay"));
    print(search(root, "amit"));
    print(search(root, "kumar"));
    print(search(root, "akhilesh"));

    delete_word(root, "akhil");

    print(search(root, "akhil"));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
