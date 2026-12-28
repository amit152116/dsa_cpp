// Stack as a linked list, and problems that a stack solves: reversing, and
// converting infix expressions to postfix and prefix.
// Time: O(1) for push, pop and top, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

#include <utility>
using namespace std;

//------------------  Implementing Stack using Linked List -------------------
struct Node {
    int val;
    Node* next{nullptr};

    explicit Node(int val) : val(val) {}
};

class Stack {
  private:

    Node* head_{nullptr};

  public:

    Stack() = default;

    ~Stack() {
        while (head_) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
    }

    Stack(const Stack&) = delete;
    auto operator=(const Stack&) -> Stack& = delete;

    void push(int x) {
        Node* temp = new Node(x);
        temp->next = head_;
        head_ = temp;
    }

    auto pop() -> int {
        if (head_ == nullptr) {
            print("No element remaining.");
            return -1;
        }
        int res = head_->val;
        Node* todel = head_;
        head_ = head_->next;
        delete todel;
        return res;
    }

    auto is_empty() -> bool { return head_ == nullptr; }

    auto top() -> int {
        if (head_ == nullptr) {
            print("NO element");
            return -1;
        }
        return head_->val;
    }
};

/*
 *    ----------------    Implementing Stack using Queue ------------------
 *       There are two methods for this :
 *       1. Making the Push method costly
 *       2. Making the Pop method costly
 */

/*TODO : We can also implement stack using one queue only->
  https://leetcode.com/problems/implement-stack-using-queues/
 */
class StackQueue {
  private:

    queue<int> qu1_, qu2_;

  public:

    StackQueue() = default;

    void push(int val) {
        qu2_.push(val);
        while (!qu1_.empty()) {
            qu2_.push(qu1_.front());
            qu1_.pop();
        }
        queue<int> temp = qu1_;
        qu1_ = qu2_;
        qu2_ = temp;
    }

    void pop() {
        if (qu1_.empty()) {
            print("Stack is empty");
            return;
        }
        qu1_.pop();
    }

    auto top() -> int { return qu1_.front(); }

    auto is_empty() -> bool { return qu1_.empty(); }
};

//  ---------------------------- Reversing the word ---------------------------
auto reverse_sentence(const string& s) -> string {
    stack<string> result;
    for (int x = 0; x < s.length(); x++) {
        string word;
        while (x < s.length() && s[x] != ' ') {
            word += s[x];
            x++;
        }
        result.push(word);
    }
    string reversed;
    while (!result.empty()) {
        if (!reversed.empty()) { reversed += ' '; }
        reversed += result.top();
        result.pop();
    }
    return reversed;
}

//     ------------------ Reverse the String ---------------------------
auto reverse_string(string s) -> string {
    string result = std::move(s);
    int start = 0;
    int end = result.length() - 1;
    while (start < end) {
        char temp = result[start];
        result[start] = result[end];
        result[end] = temp;
        start++;
        end--;
    }
    return result;
}

//  ---------------------------- Reverse the Stack ---------------------------
void insert_at_bottom(stack<int>& st, int data) {
    if (st.empty()) {
        st.push(data);
        return;
    }
    int topelement = st.top();
    st.pop();
    insert_at_bottom(st, data);
    st.push(topelement);
}

void reverse_stack(stack<int>& st) {
    if (st.empty()) { return; }
    int data = st.top();
    st.pop();
    reverse_stack(st);
    insert_at_bottom(st, data);
}

// ----------------------- Infix to Postfix Expression ------------------------
auto operator_rank(char c) -> int {
    if (c == '^') { return 3; }
    if (c == '*' || c == '/') { return 2; }
    if (c == '+' || c == '-') { return 1; }
    return -1;
}

// Operators of equal rank are applied from left to right: a-b-c is (a-b)-c.
// Only ^ goes from right to left: a^b^c is a^(b^c).
auto postfix_expression(const string& s) -> string {
    stack<char> st;
    string result;
    for (auto i : s) {
        if ((i >= 'a' && i <= 'z') || (i >= 'A' && i <= 'Z')) {
            result += i;
        } else if (i == '(') {
            st.push(i);

        } else if (i == ')') {
            while (!st.empty() && st.top() != '(') {
                result += st.top();
                st.pop();
            }
            if (!st.empty()) { st.pop(); }

        } else {
            while (
                !st.empty() &&
                (operator_rank(i) < operator_rank(st.top()) ||
                 (operator_rank(i) == operator_rank(st.top()) && i != '^'))) {
                result += st.top();
                st.pop();
            }
            st.push(i);
        }
    }
    while (!st.empty()) {
        result += st.top();
        st.pop();
    }
    return result;
}

// -------------------------- Infix to Prefix Expression -----------------------
auto prefix_expression(string s) -> string {
    stack<char> st;
    string result;
    s = reverse_string(s);
    for (auto i : s) {
        if ((i >= 'a' && i <= 'z') || (i >= 'A' && i <= 'Z')) {
            result += i;
        } else if (i == ')') {
            st.push(i);

        } else if (i == '(') {
            while (!st.empty() && st.top() != ')') {
                result += st.top();
                st.pop();
            }
            if (!st.empty()) { st.pop(); }

        } else {
            while (!st.empty() && (operator_rank(i) < operator_rank(st.top()) ||
                                   (i == '^' && st.top() == '^'))) {
                result += st.top();
                st.pop();
            }
            st.push(i);
        }
    }
    while (!st.empty()) {
        result += st.top();
        st.pop();
    }
    result = reverse_string(result);
    return result;
}

void print_stack(stack<int> st) {
    while (!st.empty()) {
        put(st.top(), ' ');
        st.pop();
    }
    print();
}

// Builds a random expression in all three notations. Parentheses are added only
// where the rank and direction of the operators need them.
struct Expression {
    string infix, prefix, postfix;
    int rank;
};

auto random_expression(int operators, mt19937& generator) -> Expression {
    if (operators == 0) {
        string operand(1, static_cast<char>('a' + generator() % 26));
        return {operand, operand, operand, 4};
    }
    int left_operators = generator() % operators;
    auto left = random_expression(left_operators, generator);
    auto right = random_expression(operators - 1 - left_operators, generator);
    char op = "+-*/^"[generator() % 5];
    int rank = operator_rank(op);
    if (left.rank < rank || (left.rank == rank && op == '^')) {
        left.infix = "(" + left.infix + ")";
    }
    if (right.rank < rank || (right.rank == rank && op != '^')) {
        right.infix = "(" + right.infix + ")";
    }
    return {left.infix + op + right.infix, op + left.prefix + right.prefix,
            left.postfix + right.postfix + op, rank};
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 2000; i++) {
        auto expression = random_expression(generator() % 8, generator);
        check_equal(postfix_expression(expression.infix), expression.postfix,
                    "postfix of " + expression.infix);
        check_equal(prefix_expression(expression.infix), expression.prefix,
                    "prefix of " + expression.infix);
    }

    Stack linked;
    StackQueue queues;
    stack<int> expected;
    for (int i = 0; i < 20000; i++) {
        if (generator() % 2 == 0 || expected.empty()) {
            int val = generator() % 100;
            linked.push(val);
            queues.push(val);
            expected.push(val);
        } else {
            check_equal(linked.pop(), expected.top(), "Stack::pop");
            queues.pop();
            expected.pop();
        }
        check_equal(linked.is_empty(), expected.empty(), "Stack::is_empty");
        check_equal(queues.is_empty(), expected.empty(),
                    "StackQueue::is_empty");
        if (expected.empty()) { continue; }
        check_equal(linked.top(), expected.top(), "Stack::top");
        check_equal(queues.top(), expected.top(), "StackQueue::top");
    }

    stack<int> reversed({1, 2, 3});
    reverse_stack(reversed);
    check_equal(reversed == stack<int>({3, 2, 1}), true, "reverse_stack");
    check_equal(reverse_string(""), "", "reverse empty string");
    check_equal(reverse_string("abcd"), "dcba", "reverse string");
    check_equal(reverse_sentence(""), "", "reverse empty sentence");
    check_equal(reverse_sentence("how are you"), "you are how",
                "reverse sentence");
}

void demo() {
    string s = "Hello, How are you?";
    print(reverse_sentence(s));

    stack<int> st;
    st.push(1);
    st.push(2);
    st.push(3);
    st.push(4);
    print_stack(st);
    reverse_stack(st);
    print("After reversing the Stack:");
    print_stack(st);

    string expression = "(a+b/c)*(a*d-g)";
    print("Infix Expression :", expression);
    print("Postfix Expression :", postfix_expression(expression));
    print("Prefix Expression :", prefix_expression(expression));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
