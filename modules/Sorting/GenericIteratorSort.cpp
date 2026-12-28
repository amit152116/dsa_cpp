// One sort function for arrays and linked lists.
// Idea: the sort only moves through the elements with an iterator function, so
// it does not need to know the container.
// Time: O(n^2), space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// ---------------------------------------------------------------------------
// Node definition for Linked List
// ---------------------------------------------------------------------------
struct Node {
    int data;
    Node* next{nullptr};

    explicit Node(int data) : data(data) {}
};

// ---------------------------------------------------------------------------
// Iterator Functions
// ---------------------------------------------------------------------------

// Iterator for arrays: moves to the next integer in memory.
auto iterator_array(int** p_start) -> int* {
    return reinterpret_cast<int*>(p_start) + 1;
}

// Iterator for linked list: moves to the next node's data.
auto iterator_linked_list(int** p_start) -> int* { return *(p_start + 1); }

// ---------------------------------------------------------------------------
// Comparator and Mutator
// ---------------------------------------------------------------------------

// Comparator: returns true if *a > *b (descending order).
auto my_comparator(const int* p_a, const int* p_b) -> bool {
    return *p_a > *p_b;
}

// Mutator: swaps two values in memory.
void mutator(int* p_a, int* p_b) {
    int temp = *p_a;
    *p_a = *p_b;
    *p_b = temp;
}

// ---------------------------------------------------------------------------
// Generic Sorting Function
// ---------------------------------------------------------------------------
// start     : pointer to first element/node
// iterator  : function to move to the next element
// size      : total elements to sort
//
// Implements a bubble-sort-like logic using iterators.
// ---------------------------------------------------------------------------
void sorting(int* p_start, int* (*p_iterator)(int**), int size) {
    for (int i = 0; i < size; i++) {
        int* current = p_start;
        for (int j = 0; j < size - 1; j++) {
            int* next = p_iterator(reinterpret_cast<int**>(current));
            if (next == nullptr) { break; }
            if (my_comparator(current, next)) { mutator(current, next); }
            current = next;
        }
    }
}

// Helpers for the self-check: sort a whole vector with each iterator
void sort_as_array(vector<int>& nums) {
    sorting(nums.data(), iterator_array, static_cast<int>(nums.size()));
}

void sort_as_linked_list(vector<int>& nums) {
    if (nums.empty()) { return; }
    vector<Node> nodes(nums.begin(), nums.end());
    for (size_t i = 0; i + 1 < nodes.size(); i++) {
        nodes[i].next = &nodes[i + 1];
    }
    sorting(reinterpret_cast<int*>(nodes.data()), iterator_linked_list,
            static_cast<int>(nodes.size()));
    for (size_t i = 0; i < nodes.size(); i++) {
        nums[i] = nodes[i].data;
    }
}

void self_check() {
    sorts_correctly(sort_as_array);
    sorts_correctly(sort_as_linked_list);
}

void print_all(int* p_start, int* (*p_iterator)(int**), int size) {
    for (int i = 0; i < size; i++) {
        print(*p_start);
        p_start = p_iterator(reinterpret_cast<int**>(p_start));
    }
}

void demo() {
    const int size = 8;
    int arr[size] = {4, 6, 23, 8, 57, 23, 447, 432};

    // Linked list with the same values
    vector<Node> nodes(begin(arr), end(arr));
    for (int i = 0; i + 1 < size; i++) {
        nodes[i].next = &nodes[i + 1];
    }
    int* list = reinterpret_cast<int*>(nodes.data());

    // Example: swap first and fifth element in array
    mutator(arr, arr + 4);

    print("Array Traversal:");
    print_all(arr, iterator_array, size);
    print("\nLinked List Traversal:");
    print_all(list, iterator_linked_list, size);

    sorting(arr, iterator_array, size);
    sorting(list, iterator_linked_list, size);

    print("\nSorted Array:");
    print_all(arr, iterator_array, size);
    print("\nSorted Linked List:");
    print_all(list, iterator_linked_list, size);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
