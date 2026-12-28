#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

/*
 *            Arr[(i-1)/2]	Returns the parent node
 *            Arr[(2*i)+1]	Returns the left child node
 *            Arr[(2*i)+2]	Returns the right child node
 */
class MinHeap {
  private:

    vector<int> arr_;
    int size_{0};

    static auto parent(int i) -> int { return (i - 1) / 2; }

    static auto left(int i) -> int { return (2 * i) + 1; }

    static auto right(int i) -> int { return (2 * i) + 2; }

    void print() {
        for (auto it : arr_) {
            ::put(it, ',');
        }
        ::print();
    }

  public:

    MinHeap() = default;

    auto top() -> int {
        ::print(arr_[0]);
        return arr_[0];
    }

    void pop() {
        if (size_ == 0) { return; }
        swap(arr_[0], arr_[size_ - 1]);
        arr_.pop_back();
        size_--;
        int idx = 0;

        while (idx < size_) {
            int left = MinHeap::left(idx);
            int right = MinHeap::right(idx);
            int min_idx = idx;
            if (left < size_ && arr_[min_idx] > arr_[left]) { min_idx = left; }
            if (right < size_ && arr_[min_idx] > arr_[right]) {
                min_idx = right;
            }
            if (min_idx != idx) {
                swap(arr_[min_idx], arr_[idx]);
                idx = min_idx;
            } else {
                break;
            }
        }

        print();
    }

    void push(int x) {
        arr_.push_back(x);
        size_++;
        int idx = size_ - 1;
        while (idx > 0) {
            int parent = MinHeap::parent(idx);
            if (arr_[parent] > arr_[idx]) {
                swap(arr_[parent], arr_[idx]);
                idx = parent;
            } else {
                break;
            }
        }
        print();
    }

    auto min_heapify(vector<int> heap) const -> vector<int> {
        for (int i = size_ - 1; i >= 0; i--) {
            int parent = MinHeap::parent(i);
            if (heap[i] < heap[parent]) { swap(heap[i], heap[parent]); }
        }
        return heap;
    }
};

auto main() -> int {
    MinHeap heap;
    heap.push(25);
    heap.push(24);
    heap.push(358);
    heap.push(398);
    heap.push(15);
    heap.push(9);
    heap.push(7);
    heap.pop();
    heap.pop();
    heap.pop();
    heap.pop();
    heap.pop();
    heap.pop();
    return 0;
}
