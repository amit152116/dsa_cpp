#include <bits/stdc++.h>

#include <utility>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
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

    void push(int x) {
        Node* temp = new Node(x);
        temp->next = head_;
        head_ = temp;
    }

    auto pop() -> int {
        if (head_ == nullptr) {
            cout << "No element remaining.\n";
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
            cout << "NO element";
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
        if (qu1_.empty()) { cout << "Stack is empty " << '\n'; }
        qu1_.pop();
    }
};

//  ---------------------------- Reversing the word ---------------------------
void reverse_sentence(string s) {
    stack<string> result;
    for (int x = 0; x < s.length(); x++) {
        string word;
        while (s[x] != ' ' && x < s.length()) {
            word += s[x];
            x++;
        }
        result.push(word);
    }
    while (!result.empty()) {
        cout << result.top() << " ";
        result.pop();
    }
    cout << "\n\n";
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
            while (!st.empty() && operator_rank(i) < operator_rank(st.top())) {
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
            while (!st.empty() && operator_rank(i) < operator_rank(st.top())) {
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
        cout << st.top() << " ";
        st.pop();
    }
    cout << "\n\n";
}

auto main() -> int {
    string s = "Hello, How are you?";
    reverse_sentence(s);

    stack<int> st;
    st.push(1);
    st.push(2);
    st.push(3);
    st.push(4);
    print_stack(st);
    reverse_stack(st);
    cout << "After reversing the Stack: " << '\n';
    print_stack(st);

    string expression = "(a+b/c)*(a*d-g)";
    cout << "Infix Expression : " << expression << '\n';
    cout << "Postfix Expression : " << postfix_expression(expression) << '\n';
    cout << "Prefix Expression : " << prefix_expression(expression) << '\n';

    return 0;
}
