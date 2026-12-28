// Queue as a linked list, from two stacks and more.
// Idea: a linked list with pointers to both ends adds and removes in O(1).
// Time: O(1) for the linked list, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

/*
 *    -----------------------------    Implementing Queue using Linked List
 * ---------------------------
 */
struct Node {
    int val;
    Node* next{nullptr};

    explicit Node(int val) : val(val) {}
};

class Queue {
  private:

    Node* front_{nullptr};
    Node* back_{nullptr};

  public:

    Queue() = default;

    ~Queue() {
        while (front_) {
            Node* next = front_->next;
            delete front_;
            front_ = next;
        }
    }

    Queue(const Queue&) = delete;
    auto operator=(const Queue&) -> Queue& = delete;

    void push(int val) {
        Node* temp = new Node(val);
        if (front_) {
            back_->next = temp;
            back_ = temp;
        } else {
            front_ = temp;
            back_ = temp;
        }
    }

    void pop() {
        if (front_) {
            Node* to_delete = front_;
            front_ = front_->next;
            delete to_delete;
            if (!front_) { back_ = nullptr; }
        } else {
            ::print("Queue is empty");
        }
    }

    auto empty() -> bool { return front_ == nullptr; }

    auto front_element() -> int { return front_->val; }

    void print() {
        Node* temp = front_;
        while (temp) {
            ::put(temp->val, " -> ");
            temp = temp->next;
        }
        ::print();
    }

    auto back_element() -> int { return back_->val; }
};

/*
 *    -----------------------------    Implementing Queue using Stack
 * ---------------------------
 */
class QueueStack {
  private:

    stack<int> st1_;
    stack<int> st2_;

  public:

    QueueStack() = default;

    void push(int val) { st1_.push(val); }

    void pop() {
        if (st1_.empty() && st2_.empty()) {
            ::print("Queue is empty");
            return;
        }
        peek();
        st2_.pop();
    }

    auto peek() -> int {
        if (st2_.empty()) {
            while (!st1_.empty()) {
                st2_.push(st1_.top());
                st1_.pop();
            }
        }
        return st2_.top();
    }

    auto empty() -> bool { return st1_.empty() && st2_.empty(); }
};

void self_check() {
    Queue linked;
    QueueStack stacks;
    queue<int> expected;
    mt19937 generator(42);
    for (int i = 0; i < 20000; i++) {
        if (generator() % 2 == 0 || expected.empty()) {
            int val = generator() % 100;
            linked.push(val);
            stacks.push(val);
            expected.push(val);
        } else {
            linked.pop();
            stacks.pop();
            expected.pop();
        }
        check_equal(linked.empty(), expected.empty(), "Queue::empty");
        check_equal(stacks.empty(), expected.empty(), "QueueStack::empty");
        if (expected.empty()) { continue; }
        check_equal(linked.front_element(), expected.front(), "Queue front");
        check_equal(linked.back_element(), expected.back(), "Queue back");
        check_equal(stacks.peek(), expected.front(), "QueueStack::peek");
    }
}

void demo() {
    priority_queue<int, vector<int>, std::greater<>> q;
    q.push(5);
    q.push(4);
    q.push(9);
    ::print(q.top());
    q.pop();
    ::print(q.top());

    stack<int> st;
    st.push(2);
    st.push(3);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
