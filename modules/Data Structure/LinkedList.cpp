#include <initializer_list>
#include <iostream>
#include <unordered_set>
using namespace std;

class Node {
  public:

    int data;
    Node* next{nullptr};

    explicit Node(int val) : data(val) {}

    void insert_at_tail(int val) {
        Node* n = new Node(val);
        Node* temp = this;
        while (temp->next != nullptr) {
            temp = temp->next;
        }
        temp->next = n;
    }

    void display_list() {
        Node* temp = this;
        while (temp != nullptr) {
            cout << temp->data << " -> ";
            temp = temp->next;
        }
        cout << "NULL\n";
    }

    auto insert_at_head(int val) -> Node* {
        Node* n = new Node(val);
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

// Deletes every node once, even if the lists intersect
void delete_lists(initializer_list<Node*> heads) {
    unordered_set<Node*> nodes;
    for (auto* node : heads) {
        while (node != nullptr && nodes.insert(node).second) {
            node = node->next;
        }
    }
    for (auto* node : nodes) {
        delete node;
    }
}

/*---------------------      Delete the Node of the Linked List
 * ---------------------------*/
void delete_node(Node*& head, int val) {
    Node* temp = head;
    while (temp->next->data != val) {
        temp = temp->next;
    }
    Node* del_node = temp->next;
    temp->next = temp->next->next;
    delete del_node;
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

void make_cycle(Node*& head, int pos) {
    Node* temp = head;
    Node* start_node = nullptr;
    int count = 1;
    while (temp->next != nullptr) {
        if (count = pos) { start_node = temp; }
        temp = temp->next;
        count++;
    }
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
    Node* tail = head;
    Node* new_tail = nullptr;
    Node* new_head = nullptr;
    int l = head->length();
    int count = 1;
    while (tail->next != nullptr) {
        if (count == l - k) { new_tail = tail; }
        if (count == l - k + 1) { new_head = tail; }
        count++;
        tail = tail->next;
    }
    new_tail->next = nullptr;
    tail->next = head;
    return new_head;
}

/* --------------------------     Sorting Linked List Using Merge Sort
 * ----------------------------*/
void merge_sorting(Node** p_head) {
    if (!p_head || !(*p_head)->next) { return; }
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

auto main() -> int {
    Node* head = new Node(10);
    head->insert_at_tail(20);
    head->insert_at_tail(30);
    head->insert_at_tail(40);
    head->display_list();

    head = head->insert_at_head(5);
    head->display_list();

    // cout<< head->search(5)<< "\n";
    // cout<< head->search(25)<< "\n";

    // head->deleteNode(20);
    // head->displayList();

    // head=head->reverseList();
    // head->displayList();

    head = reverse_recursively(head);
    cout << "After Recursion of Linked List: " << '\n';
    head->display_list();

    head = reverse_k(head, 3);
    cout << "Reverse K node :\n";
    head->display_list();

    // make_cycle(head,0);
    // cout<<detect_cycle(head)<<"\n";
    // remove_cycle(head);
    // cout<<detect_cycle(head)<<"\n";
    // head->displayList();

    Node* head2 = new Node(20);
    head2->insert_at_tail(25);
    head2->insert_at_tail(30);
    head2->display_list();
    intersect(head, head2, 3);
    head2->display_list();
    cout << "Intersection point : " << intersection_point(head, head2)
         << "\n\n";

    Node* list1 = new Node(1);
    list1->insert_at_tail(4);
    list1->insert_at_tail(6);
    list1->insert_at_tail(8);
    list1->insert_at_tail(12);
    list1->display_list();

    Node* list2 = new Node(3);
    list2->insert_at_tail(7);
    list2->insert_at_tail(9);
    list2->insert_at_tail(13);
    list2->insert_at_tail(17);
    list2->display_list();

    Node* sorted = merge_recursively(list1, list2);
    cout << "After Merging two Linked List: ";
    sorted->display_list();

    even_after_odd(sorted);
    cout << "After Even Odd Linked List: ";
    sorted->display_list();

    merge_sorting(&sorted);
    cout << "After Merge Sort : ";
    sorted->display_list();

    head->display_list();
    head = append(head, 2);
    head->display_list();

    delete_lists({head, head2, sorted});
    return 0;
}
