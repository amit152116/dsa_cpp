#pragma once
#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)

using namespace std;

class DisjointSet {
  private:

    int n_ = 1e5;
    vector<int> parent_;
    vector<int> size_;

  public:

    DisjointSet() {
        parent_ = vector<int>(n_);
        size_ = vector<int>(n_);
        for (int i = 0; i < n_; i++) {
            make_set(i);
        }
    }

    void make_set(int v) {
        parent_[v] = v;
        size_[v] = 1;
    }

    auto find_set(int v) -> int {
        if (parent_[v] == v) { return v; }
        return parent_[v] = find_set(parent_[v]);
    }

    void union_sets(int v1, int v2) {
        int a = find_set(v1);
        int b = find_set(v2);
        if (a != b) {
            if (size_[a] < size_[b]) { swap(a, b); }
            parent_[b] = a;
            size_[a] += size_[b];
        }
    }
};
