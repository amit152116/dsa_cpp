// Queue that also returns its minimum, in three versions.
// Idea: drop elements that can never become the minimum, or build the queue
// from two stacks that know their minimum.
// Time: O(1) amortized per operation, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <algorithm>
#include <deque>
#include <random>
#include <stack>
#include <utility>
#include <vector>

/*
 * MinQueue
 * --------
 * A monotonic queue that supports:
 *   - O(1) amortized push
 *   - O(1) amortized pop (if we know which element is leaving)
 *   - O(1) minimum() query
 *
 * Idea:
 * -----
 * Maintain a deque in **increasing order** of values.
 *   - push(val): Pop from the back until all elements >= val are removed,
 *                then push val.
 *   - pop(val): If the front == val, pop it.
 *   - front(): Returns the current minimum.
 *   - min(): Same as front(), since the deque is always monotonic.
 *
 * Typical use:
 *   - Sliding window minimum problems.
 */
class MinQueue {
  private:

    std::deque<int> queue_;  // Monotonic increasing deque

  public:

    // Insert an element while maintaining monotonic property
    void push(int val) {
        while (!queue_.empty() && queue_.back() > val) {
            queue_.pop_back();
        }
        queue_.emplace_back(val);
    }

    // Remove element 'val' from the queue front (if it matches)
    auto pop(int val) -> int {
        int remove = -1;
        if (!queue_.empty() && queue_.front() == val) {
            remove = val;
            queue_.pop_front();
        }
        return remove;
    }

    // Get the current minimum element (front of deque)
    auto front() -> int { return queue_.front(); }

    // Alias for front() — minimum is always at the front
    auto min() -> int { return queue_.front(); }
};

/*
 * MinQueue2
 * ---------
 * An alternative monotonic queue that tracks element indices.
 *
 * Idea:
 * -----
 * - Each element stored as {value, index}.
 * - "added" = counter for inserted elements.
 * - "removed" = counter for how many elements have been logically removed.
 *
 * Operations:
 *   - push(val): Maintain monotonic increasing order by removing back elements
 *                greater than val, then push {val, index}.
 *   - pop(): Remove from front if its index == removed (i.e., it's expired).
 *   - minium(): Returns the current minimum (queue.front().first).
 *
 * Advantage:
 *   - Useful for sliding window problems, since we don’t need to explicitly
 *     know the element value to pop — we pop by index.
 */
class MinQueue2 {
  private:

    std::deque<std::pair<int, int>> queue_;  // {value, index}
    int added_ = 0;                          // Count of inserted elements
    int removed_ = 0;                        // Count of removed elements

  public:

    // Insert an element with its "added" index
    void push(int val) {
        while (!queue_.empty() && queue_.back().first > val) {
            queue_.pop_back();
        }
        queue_.emplace_back(val, added_++);
    }

    // Remove expired elements (those whose index == removed)
    auto pop() -> int {
        int val = -1;
        while (!queue_.empty() && queue_.front().second == removed_) {
            val = queue_.front().first;
            queue_.pop_front();
        }
        removed_++;
        return val;
    }

    // Return current minimum element
    auto minium() -> int { return queue_.front().first; }
};

/*
 * MinQueue3
 * ----------
 * A queue implementation that supports:
 *   - O(1) amortized push
 *   - O(1) amortized pop
 *   - O(1) minimum() operation (get min element in the queue)
 *
 * Idea:
 * -----
 * We use two stacks (`push_stack` and `pop_stack`) to simulate a queue.
 * Each stack stores pairs: {value, current_min}.
 *   - push_stack: stores new elements when they are pushed.
 *   - pop_stack: stores elements in reverse order when popping.
 *
 * By storing the running minimum in each stack, we can always query the
 * minimum in O(1) time by comparing the top of both stacks.
 */
class MinQueue3 {
  private:

    // Each stack element = {value, minimum_up_to_this_point}
    std::stack<std::pair<int, int>> push_stack_, pop_stack_;

  public:

    /*
     * push(val)
     * ----------
     * Adds a new element to the queue.
     * Updates the minimum in push_stack as the minimum between:
     *   - the new element, and
     *   - the current min in push_stack (if it exists).
     */
    void push(int val) {
        int min_val =
            push_stack_.empty() ? val : std::min(val, push_stack_.top().second);
        push_stack_.emplace(val, min_val);
    }

    /*
     * pop()
     * -----
     * Removes the front element of the queue.
     *
     * If pop_stack is empty, we move all elements from push_stack → pop_stack.
     *   - While transferring, we maintain the running minimum in pop_stack.
     *   - This reversal ensures the oldest element (queue front) is on top of
     * pop_stack.
     */
    auto pop() -> int {
        if (pop_stack_.empty()) {
            while (!push_stack_.empty()) {
                int element = push_stack_.top().first;
                push_stack_.pop();

                int min_val = pop_stack_.empty()
                                ? element
                                : std::min(element, pop_stack_.top().second);

                pop_stack_.emplace(element, min_val);
            }
        }

        int pop_val = pop_stack_.top().first;
        pop_stack_.pop();
        return pop_val;
    }

    /*
     * minimum()
     * ---------
     * Returns the minimum element currently in the queue.
     *
     * Cases:
     *   - If one stack is empty, the min is in the other stack.
     *   - If both are non-empty, the min is the smaller of:
     *        push_stack.top().second  and  pop_stack.top().second
     */
    auto minimum() -> int {
        if (push_stack_.empty() || pop_stack_.empty()) {
            return push_stack_.empty() ? pop_stack_.top().second
                                       : push_stack_.top().second;
        }
        return std::min(push_stack_.top().second, pop_stack_.top().second);
    }
};

void self_check() {
    MinQueue by_value;
    MinQueue2 by_index;
    MinQueue3 two_stacks;
    std::deque<int> expected;
    std::mt19937 generator(42);
    for (int i = 0; i < 20000; i++) {
        if (generator() % 2 == 0 || expected.empty()) {
            int val = generator() % 100;
            by_value.push(val);
            by_index.push(val);
            two_stacks.push(val);
            expected.push_back(val);
        } else {
            by_value.pop(expected.front());
            by_index.pop();
            check_equal(two_stacks.pop(), expected.front(), "MinQueue3::pop");
            expected.pop_front();
        }
        if (expected.empty()) { continue; }
        int min = *std::min_element(expected.begin(), expected.end());
        check_equal(by_value.min(), min, "MinQueue::min");
        check_equal(by_index.minium(), min, "MinQueue2::minium");
        check_equal(two_stacks.minimum(), min, "MinQueue3::minimum");
    }
}

void demo() {
    // Sliding window minimum
    std::vector<int> arr = {4, 2, 12, 3, 8, 7, 9};
    size_t window = 3;
    MinQueue2 queue;
    for (size_t i = 0; i < arr.size(); i++) {
        queue.push(arr[i]);
        if (i + 1 < window) { continue; }
        put(queue.minium(), ' ');
        queue.pop();
    }
    print();
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
