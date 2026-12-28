#include <bits/stdc++.h>

/*
 * MinStack
 * --------
 * A stack that supports:
 *   - O(1) push
 *   - O(1) pop
 *   - O(1) min() → get the minimum element in the stack
 *
 * Idea:
 * -----
 * Instead of storing just values in the stack, we store pairs:
 *   {value, current_min_up_to_this_point}
 *
 * This way, at any time:
 *   - stack.top().first  = actual value
 *   - stack.top().second = minimum of stack from bottom → top
 *
 * On push(val):
 *   - new_min = min(val, top().second if stack not empty)
 *   - push {val, new_min}
 *
 * On pop():
 *   - just pop and return the stored value
 *
 * On min():
 *   - return stack.top().second
 */
class MinStack {
  private:

    std::stack<std::pair<int, int>> stack_;  // {value, min_so_far}

  public:

    // Push a value and maintain running minimum
    void push(int val) {
        int min_val = stack_.empty() ? val : std::min(val, stack_.top().second);
        stack_.emplace(val, min_val);
    }

    // Pop top value and return it
    auto pop() -> int {
        int val = stack_.top().first;
        stack_.pop();
        return val;
    }

    // Get current minimum
    auto min() -> int { return stack_.top().second; }
};

auto main(int /*argc*/, char* /*argv*/[]) -> int {
    std::vector<int> arr = {1, 2, 3, 4, 5};

    return 0;
}
