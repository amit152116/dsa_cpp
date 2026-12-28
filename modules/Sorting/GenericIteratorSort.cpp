// ============================================================================
//  Generic Iterator and Sorting Example
// ============================================================================
//  This program demonstrates how to implement generic traversal (iterator-like
//  functions) and sorting over different data structures (array and linked
//  list) using a uniform interface.
//
//  Key ideas:
//  - Iterator abstraction for arrays and linked lists.
//  - Comparator and mutator (swap) functions for sorting.
//  - Generic sorting function that works with different iterators.
// ============================================================================

#include "utils/randomNumbers.hpp"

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

// ---------------------------------------------------------------------------
// Main Function
// ---------------------------------------------------------------------------
auto main() -> int {
    // Example input array
    int arr[8] = {4, 6, 23, 8, 57, 23, 447, 432};

    // Construct linked list with array values
    Node* head = new Node(-1);  // dummy head
    Node* temp = head;
    for (auto it : arr) {
        Node* curr = new Node(it);
        temp->next = curr;
        temp = temp->next;
    }

    // Array and linked list start pointers
    int* array_start = arr;
    int* node_start = reinterpret_cast<int*>(head->next);

    // Example: swap first and fifth element in array
    mutator(arr, arr + 4);

    // Traverse array using iteratorArray
    cout << "Array Traversal:" << '\n';
    for (int i = 0; i < 8; i++) {
        cout << *array_start << '\n';
        array_start = iterator_array(reinterpret_cast<int**>(array_start));
    }

    // Traverse linked list using iteratorLinkedList
    cout << "\nLinked List Traversal:" << '\n';
    for (int i = 0; i < 8; i++) {
        cout << *node_start << '\n';
        node_start = iterator_linked_list(reinterpret_cast<int**>(node_start));
    }

    // Reset start pointers
    array_start = arr;
    node_start = reinterpret_cast<int*>(head->next);

    // Sort array and linked list
    sorting(array_start, iterator_array, 8);
    sorting(node_start, iterator_linked_list, 8);

    // Print sorted array
    cout << "\nSorted Array:" << '\n';
    for (int i = 0; i < 8; i++) {
        cout << *array_start << '\n';
        array_start = iterator_array(reinterpret_cast<int**>(array_start));
    }

    // Print sorted linked list
    cout << "\nSorted Linked List:" << '\n';
    for (int i = 0; i < 8; i++) {
        cout << *node_start << '\n';
        node_start = iterator_linked_list(reinterpret_cast<int**>(node_start));
    }

    while (head != nullptr) {
        Node* next = head->next;
        delete head;
        head = next;
    }

    bool correct =
        sorts_correctly(sort_as_array) && sorts_correctly(sort_as_linked_list);
    return correct ? 0 : 1;
}
