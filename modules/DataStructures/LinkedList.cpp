// Singly linked list: reverse, merge, cycles, intersection, merge sort and
// more.
// Idea: change the links between nodes instead of moving values.
// Time: O(n) per operation, O(n log n) for the sort
// Space: O(1), O(log n) for the sort

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/pool.hpp"

#include <algorithm>
#include <random>
#include <vector>
using namespace std;

class Node {
  public:

    int data;
    Node* next{nullptr};

    explicit Node(int val) : data(val) {}

    void insert_at_tail(Pool<Node>& pool, int val) {
        Node* n = pool.make(val);
        Node* temp = this;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = n;
    }

    void display_list() {
        Node* temp = this;
        while (temp != nullptr) {
            put(temp->data, " -> ");
            temp = temp->next;
        }
        print("NULL");
    }

    auto insert_at_head(Pool<Node>& pool, int val) -> Node* {
        Node* n = pool.make(val);
        n->next = this;
        return n;
    }

    auto search(int key) -> bool {
        Node* temp = this;
        while (temp != nullptr) {
            if (temp->data == key) { return true; }
            temp = temp->next;
        }
        return false;
    }

    auto length() -> int {
        Node* head = this;
        int count = 0;
        while (head != nullptr) {
            head = head->next;
            count++;
        }
        return count;
    }
};

/*---------------------      Delete the Node of the Linked List
 * ---------------------------*/
// Removes the first node with this value, if there is one. The pool frees it.
void delete_node(Node*& head, int val) {
    if (head == nullptr) { return; }
    Node* temp = head;
    if (head->data == val) {
        head = head->next;
        return;
    }
    while (temp->next != nullptr && temp->next->data != val) {
        temp = temp->next;
    }
    if (temp->next == nullptr) { return; }
    temp->next = temp->next->next;
}

/*-------------------------  Reverse the Linked List in Iterative way
 * --------------------*/
// * Linked list can also be reversed by using Stack.

auto reverse_list(Node*& head) -> Node* {
    Node* previous = nullptr;
    Node* current = head;
    Node* forward = nullptr;
    while (current != nullptr) {
        forward = current->next;
        current->next = previous;
        previous = current;
        current = forward;
    }
    return previous;
}

/* --------------------      Reverse the Linked List Recursively
 * ------------------------*/

auto reverse_recursively(Node*& head) -> Node* {
    if (head == nullptr || head->next == nullptr) { return head; }
    Node* newhead = reverse_recursively(head->next);
    head->next->next = head;
    head->next = nullptr;

    return newhead;
}

/*---------------------      Reverse the kth node in Linked List
 * -----------------------*/

auto reverse_k(Node*& head, int k) -> Node* {
    int count = 0;
    Node* previous = nullptr;
    Node* current = head;
    Node* next = nullptr;
    while (current != nullptr && count < k) {
        next = current->next;
        current->next = previous;
        previous = current;
        current = next;
        count++;
    }
    if (next != nullptr) { head->next = reverse_k(next, k); }
    return previous;
}

/* -------------------     Detection & Removal of Cycle in Linked List
 * -------------------*/
/*-----------------------------     (Floyd's Cycle Algorithm)
 * -------------------------------*/

// Links the last node to the node at pos (counted from 1). No cycle if pos is
// 0.
void make_cycle(Node*& head, int pos) {
    Node* temp = head;
    Node* start_node = nullptr;
    int count = 1;
    while (temp->next != nullptr) {
        if (count == pos) { start_node = temp; }
        temp = temp->next;
        count++;
    }
    if (count == pos) { start_node = temp; }
    temp->next = start_node;
}

auto detect_cycle(Node*& head) -> bool {
    Node* slow = head;
    Node* fast = head;
    while (fast && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) { return true; }
    }
    return false;
}

void remove_cycle(Node*& head) {
    Node* slow = head;
    Node* fast = head;
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;
        fast = fast->next->next;
        if (slow == fast) {
            fast = head;
            if (slow == fast) {
                while (slow->next != fast) {
                    slow = slow->next;
                }
            } else {
                while (fast->next != slow->next) {
                    fast = fast->next;
                    slow = slow->next;
                }
            }
            slow->next = nullptr;
            break;
        }
    }
}

/*-------------------------   Intersection point in 2 Linked List
 * ---------------------------------*/

void intersect(Node*& head1, Node*& head2, int pos) {
    pos--;
    Node* temp1 = head1;
    Node* temp2 = head2;
    while (pos--) {
        temp1 = temp1->next;
    }
    while (temp2->next != nullptr) {
        temp2 = temp2->next;
    }
    temp2->next = temp1;
}

auto intersection_point(Node* p_head1, Node* p_head2) -> int {
    int l1 = p_head1->length();
    int l2 = p_head2->length();
    Node* ptr1 = nullptr;
    Node* ptr2 = nullptr;
    int d = 0;
    if (l1 > l2) {
        ptr1 = p_head1;
        ptr2 = p_head2;
        d = l1 - l2;
    } else {
        ptr1 = p_head2;
        ptr2 = p_head1;
        d = l2 - l1;
    }
    while (d--) {
        ptr1 = ptr1->next;
        if (ptr1 == nullptr) { return -1; }
    }
    while (ptr1 != nullptr && ptr2 != nullptr) {
        if (ptr1 == ptr2) { return ptr1->data; }
        ptr1 = ptr1->next;
        ptr2 = ptr2->next;
    }
    return -1;
}

/* --------------------------      Merge two Sorted Linked List
 * ----------------------------*/

auto merge(Node* p_head1, Node* p_head2) -> Node* {
    Node dummy_node(-1);
    Node* temp1 = p_head1;
    Node* temp2 = p_head2;
    Node* temp3 = &dummy_node;
    while (temp1 != nullptr && temp2 != nullptr) {
        if (temp1->data <= temp2->data) {
            temp3->next = temp1;
            temp1 = temp1->next;
        } else {
            temp3->next = temp2;
            temp2 = temp2->next;
        }
        temp3 = temp3->next;
    }
    while (temp1 != nullptr) {
        temp3->next = temp1;
        temp1 = temp1->next;
        temp3 = temp3->next;
    }
    while (temp2 != nullptr) {
        temp3->next = temp2;
        temp2 = temp2->next;
        temp3 = temp3->next;
    }
    return dummy_node.next;
}

/* -------------------------------       Merge Sorted List Recursively
 * ---------------------------------*/
auto merge_recursively(Node*& head1, Node*& head2) -> Node* {
    if (head1 == nullptr && head2 == nullptr) { return nullptr; }

    if (head1 == nullptr) { return head2; }
    if (head2 == nullptr) { return head1; }
    Node* result = nullptr;
    if (head1->data <= head2->data) {
        result = head1;
        result->next = merge_recursively(head1->next, head2);
    } else {
        result = head2;
        result->next = merge_recursively(head1, head2->next);
    }
    return result;
}

/* ---------------------------       Even position Node after Odd position Node
 * -------------------------*/
void even_after_odd(Node*& head) {
    if (head == nullptr) { return; }
    Node* odd = head;
    Node* even = head->next;
    Node* even_start = even;
    while (odd->next != nullptr && even->next != nullptr) {
        odd->next = even->next;
        odd = odd->next;
        even->next = odd->next;
        even = even->next;
    }
    odd->next = even_start;
}

/* ------------------------       Append Last K nodes to start of Linked List
 * ---------------*/
auto append(Node*& head, int k) -> Node* {
    if (head == nullptr) { return nullptr; }
    int l = head->length();
    k %= l;
    if (k == 0) { return head; }

    Node* new_tail = head;
    for (int i = 1; i < l - k; i++) {
        new_tail = new_tail->next;
    }
    Node* new_head = new_tail->next;
    Node* tail = new_head;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    new_tail->next = nullptr;
    tail->next = head;
    return new_head;
}

/* --------------------------     Sorting Linked List Using Merge Sort
 * ----------------------------*/
void merge_sorting(Node** p_head) {
    if (!p_head || !*p_head || !(*p_head)->next) { return; }
    Node* first = *p_head;
    Node* second = nullptr;
    Node* fast = first->next;
    Node* slow = *p_head;
    while (fast && fast->next) {
        slow = slow->next;
        fast = fast->next->next;
    }
    second = slow->next;
    slow->next = nullptr;
    merge_sorting(&first);
    merge_sorting(&second);
    *p_head = merge(first, second);
}

auto make_list(Pool<Node>& pool, const vector<int>& values) -> Node* {
    Node* head = nullptr;
    for (auto it = values.rbegin(); it != values.rend(); ++it) {
        Node* node = pool.make(*it);
        node->next = head;
        head = node;
    }
    return head;
}

auto to_vector(Node* p_head) -> vector<int> {
    vector<int> values;
    while (p_head != nullptr) {
        values.push_back(p_head->data);
        p_head = p_head->next;
    }
    return values;
}

void self_check() {
    mt19937 generator(42);
    auto random_values = [&generator](int size) {
        vector<int> values(size);
        for (auto& value : values) {
            value = generator() % 20;
        }
        return values;
    };
    // Applies change to a list and compares the result
    auto check = [](const vector<int>& values, const vector<int>& expected,
                    const string& name, auto change) {
        Pool<Node> pool;
        Node* head = make_list(pool, values);
        head = change(pool, head);
        check_equal(to_vector(head), expected,
                    fmt::format("{} of {}", name, values));
    };

    for (int i = 0; i < 1000; i++) {
        auto values = random_values(generator() % 10);
        int size = values.size();
        auto sorted = values;
        sort(sorted.begin(), sorted.end());
        auto reversed = values;
        reverse(reversed.begin(), reversed.end());

        check(values, reversed, "reverse_list",
              [](Pool<Node>& /*pool*/, Node* head) {
                  return reverse_list(head);
              });
        check(values, reversed, "reverse_recursively",
              [](Pool<Node>& /*pool*/, Node* head) {
                  return reverse_recursively(head);
              });
        check(values, sorted, "merge_sorting",
              [](Pool<Node>& /*pool*/, Node* head) {
                  merge_sorting(&head);
                  return head;
              });

        int k = 1 + generator() % 5;
        auto groups = values;
        for (int start = 0; start < size; start += k) {
            reverse(groups.begin() + start,
                    groups.begin() + min(start + k, size));
        }
        check(values, groups, fmt::format("reverse_k {}", k),
              [k](Pool<Node>& /*pool*/, Node* head) {
                  return reverse_k(head, k);
              });

        auto rotated = values;
        if (size > 0) {
            rotate(rotated.begin(), rotated.end() - k % size, rotated.end());
        }
        check(
            values, rotated, fmt::format("append {}", k),
            [k](Pool<Node>& /*pool*/, Node* head) { return append(head, k); });

        vector<int> odd_even;
        for (int start : {0, 1}) {
            for (int j = start; j < size; j += 2) {
                odd_even.push_back(values[j]);
            }
        }
        check(values, odd_even, "even_after_odd",
              [](Pool<Node>& /*pool*/, Node* head) {
                  even_after_odd(head);
                  return head;
              });

        int val = generator() % 20;
        auto erased = values;
        auto found = find(erased.begin(), erased.end(), val);
        if (found != erased.end()) { erased.erase(found); }
        check(values, erased, fmt::format("delete_node {}", val),
              [val](Pool<Node>& /*pool*/, Node* head) {
                  delete_node(head, val);
                  return head;
              });

        auto other = random_values(generator() % 10);
        sort(other.begin(), other.end());
        vector<int> merged(sorted.size() + other.size());
        merge(sorted.begin(), sorted.end(), other.begin(), other.end(),
              merged.begin());
        check(sorted, merged, "merge", [&other](Pool<Node>& pool, Node* head) {
            return merge(head, make_list(pool, other));
        });
        check(sorted, merged, "merge_recursively",
              [&other](Pool<Node>& pool, Node* head) {
                  Node* head2 = make_list(pool, other);
                  return merge_recursively(head, head2);
              });

        if (size == 0) { continue; }
        for (int pos = 0; pos <= size; pos++) {
            check(values, values, fmt::format("cycle to node {}", pos),
                  [pos, size](Pool<Node>& /*pool*/, Node* head) {
                      make_cycle(head, pos);
                      if (pos > 0) {
                          Node* start = head;
                          for (int j = 1; j < pos; j++) {
                              start = start->next;
                          }
                          Node* last = start;
                          for (int j = pos; j < size; j++) {
                              last = last->next;
                          }
                          check_equal(last->next == start, true, "make_cycle");
                      }
                      check_equal(detect_cycle(head), pos > 0, "detect_cycle");
                      remove_cycle(head);
                      return head;
                  });
        }

        Pool<Node> pool;
        Node* head1 = make_list(pool, values);
        Node* head2 = make_list(pool, random_values(1 + generator() % 10));
        check_equal(intersection_point(head1, head2), -1, "no intersection");
        int pos = 1 + generator() % size;
        intersect(head1, head2, pos);
        check_equal(intersection_point(head1, head2), values[pos - 1],
                    "intersection_point");
    }
}

void demo_single_list() {
    Pool<Node> pool;
    Node* head = pool.make(10);
    head->insert_at_tail(pool, 20);
    head->insert_at_tail(pool, 30);
    head->insert_at_tail(pool, 40);
    head->display_list();

    head = head->insert_at_head(pool, 5);
    head->display_list();

    head = reverse_recursively(head);
    print("After Recursion of Linked List:");
    head->display_list();

    head = reverse_k(head, 3);
    print("Reverse K node :");
    head->display_list();

    Node* head2 = pool.make(20);
    head2->insert_at_tail(pool, 25);
    head2->insert_at_tail(pool, 30);
    head2->display_list();
    intersect(head, head2, 3);
    head2->display_list();
    print("Intersection point :", intersection_point(head, head2));

    head->display_list();
    head = append(head, 2);
    head->display_list();
}

void demo_sorted_lists() {
    Pool<Node> pool;
    Node* list1 = pool.make(1);
    list1->insert_at_tail(pool, 4);
    list1->insert_at_tail(pool, 6);
    list1->insert_at_tail(pool, 8);
    list1->insert_at_tail(pool, 12);
    list1->display_list();

    Node* list2 = pool.make(3);
    list2->insert_at_tail(pool, 7);
    list2->insert_at_tail(pool, 9);
    list2->insert_at_tail(pool, 13);
    list2->insert_at_tail(pool, 17);
    list2->display_list();

    Node* sorted = merge_recursively(list1, list2);
    put("After Merging two Linked List: ");
    sorted->display_list();

    even_after_odd(sorted);
    put("After Even Odd Linked List: ");
    sorted->display_list();

    merge_sorting(&sorted);
    put("After Merge Sort : ");
    sorted->display_list();
}

void demo() {
    demo_single_list();
    demo_sorted_lists();
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
