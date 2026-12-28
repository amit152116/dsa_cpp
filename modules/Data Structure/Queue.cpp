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
        } else {
            back_ = nullptr;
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
        st2_.top();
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

auto main() -> int {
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
    return 0;
}
