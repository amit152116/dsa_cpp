#include "utils/logger.hpp"

#include <bits/stdc++.h>

using namespace std;

struct TrieNode {
  public:

    char data;
    TrieNode* children[26]{};
    bool is_terminal{false};

    explicit TrieNode(char ch) : data(ch) {
        for (auto& i : this->children) {
            i = nullptr;
        }
    }
};

void delete_trie(TrieNode* p_root) {
    if (!p_root) { return; }
    for (auto* child : p_root->children) {
        delete_trie(child);
    }
    delete p_root;
}

void dfs(TrieNode* p_root) {
    if (!p_root) { return; }

    print(p_root->data, p_root->is_terminal ? 1 : 0);

    for (auto& i : p_root->children) {
        dfs(i);
    }
}

void insert(TrieNode*& root, string word) {
    if (word.empty()) {
        root->is_terminal = true;
        return;
    }

    int idx = word[0] - 'a';
    TrieNode* child = nullptr;
    if (root->children[idx] != nullptr) {
        child = root->children[idx];
    } else {
        child = new TrieNode(word[0]);
        root->children[idx] = child;
    }
    insert(child, word.substr(1));
}

auto search(TrieNode* p_root, string word) -> bool {
    if (!p_root) { return false; }
    if (word.empty()) { return p_root->is_terminal; }
    int idx = word[0] - 'a';

    return search(p_root->children[idx], word.substr(1));
}

void delete_word(TrieNode*& root, string word) {
    if (!root) { return; }
    if (word.empty()) {
        root->is_terminal = false;
        return;
    }

    int idx = word[0] - 'a';
    delete_word(root->children[idx], word.substr(1));
}

auto main() -> int {
    auto* root = new TrieNode('\0');

    insert(root, "amit");
    insert(root, "kumar");
    insert(root, "akhil");
    insert(root, "akhilesh");
    dfs(root);

    print(search(root, "ajay"));
    print(search(root, "amit"));
    print(search(root, "kumar"));
    print(search(root, "akhilesh"));

    delete_word(root, "akhil");

    print(search(root, "akhil"));

    delete_trie(root);
    return 0;
}
