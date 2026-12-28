// Min heap in an array.
// Idea: a parent is never larger than its children, so the root is the minimum.
// Time: O(log n) for push and pop, O(1) for top, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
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

    // Moves the element at idx down until both children are larger
    static void sift_down(vector<int>& heap, int idx) {
        int size = heap.size();
        while (idx < size) {
            int left = MinHeap::left(idx);
            int right = MinHeap::right(idx);
            int min_idx = idx;
            if (left < size && heap[min_idx] > heap[left]) { min_idx = left; }
            if (right < size && heap[min_idx] > heap[right]) {
                min_idx = right;
            }
            if (min_idx == idx) { break; }
            swap(heap[min_idx], heap[idx]);
            idx = min_idx;
        }
    }

  public:

    MinHeap() = default;

    void print() {
        for (auto it : arr_) {
            ::put(it, ',');
        }
        ::print();
    }

    auto top() -> int { return arr_[0]; }

    void pop() {
        if (size_ == 0) { return; }
        swap(arr_[0], arr_[size_ - 1]);
        arr_.pop_back();
        size_--;
        sift_down(arr_, 0);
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
    }

    // Turns any array into a heap in O(n)
    static auto min_heapify(vector<int> heap) -> vector<int> {
        for (int i = static_cast<int>(heap.size()) / 2 - 1; i >= 0; i--) {
            sift_down(heap, i);
        }
        return heap;
    }

    [[nodiscard]] auto empty() const -> bool { return size_ == 0; }
};

void self_check() {
    MinHeap heap;
    priority_queue<int, vector<int>, greater<>> expected;
    mt19937 generator(42);
    for (int i = 0; i < 20000; i++) {
        if (generator() % 2 == 0 || expected.empty()) {
            int val = generator() % 100;
            heap.push(val);
            expected.push(val);
        } else {
            heap.pop();
            expected.pop();
        }
        check_equal(heap.empty(), expected.empty(), "MinHeap::empty");
        if (!expected.empty()) {
            check_equal(heap.top(), expected.top(), "MinHeap::top");
        }
    }

    for (int size = 0; size < 100; size++) {
        vector<int> arr(size);
        for (auto& num : arr) {
            num = generator() % 100;
        }
        auto result = MinHeap::min_heapify(arr);
        check_equal(is_heap(result.begin(), result.end(), greater<>()), true,
                    fmt::format("min_heapify of {}", arr));
        sort(arr.begin(), arr.end());
        sort(result.begin(), result.end());
        check_equal(result, arr, "elements after min_heapify");
    }
}

void demo() {
    MinHeap heap;
    for (int x : {25, 24, 358, 398, 15, 9, 7}) {
        heap.push(x);
        heap.print();
    }
    for (int i = 0; i < 6; i++) {
        heap.pop();
        heap.print();
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
