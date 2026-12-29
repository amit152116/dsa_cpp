// Tests of utils/trace.hpp: recorded steps, rejected resizes and the drawn
// frames.

#include "utils/check.hpp"
#include "utils/trace.hpp"

#include <bits/stdc++.h>
using namespace std;

// Compares with and writes from a value outside the array
template <typename T>
void insertion_sort(vector<T>& arr) {
    for (size_t i = 1; i < arr.size(); i++) {
        T value = arr[i];
        size_t j = i;
        for (; j > 0 && value < arr[j - 1]; j--) {
            arr[j] = arr[j - 1];
        }
        arr[j] = value;
    }
}

// Only swaps inside the array
template <typename T>
void selection_sort(vector<T>& arr) {
    for (size_t i = 0; i < arr.size(); i++) {
        for (size_t j = i + 1; j < arr.size(); j++) {
            if (arr[j] < arr[i]) { swap(arr[i], arr[j]); }
        }
    }
}

void check_recording() {
    auto trace = record(vector<int>{5, 2}, [](auto& arr) {
        auto outside = arr[0];                           // read
        if (arr[1] < outside) { swap(arr[0], arr[1]); }  // compare, swap
        swap(arr[0], outside);                           // write of 5 to [0]
    });
    check_equal(trace.steps(), 3U, "steps");
    check_equal(trace.state_at(2), vector<int>{2, 5}, "after the swap");
    check_equal(trace.state_at(3), vector<int>{5, 5}, "after the write");
    check_equal(trace.step(1).b_index.has_value(), false, "outside operand");
    check_equal(trace.counts_at(3).reads, 1U, "reads");

    auto copied = record(vector<int>{5, 2}, [](auto& arr) { arr[1] = arr[0]; });
    check_equal(copied.steps(), 1U, "copy inside the array, steps");
    check_equal(copied.counts_at(1).reads, 1U, "copy inside the array, reads");

    auto is_rejected = [](auto algorithm) {
        try {
            record(vector<int>{1, 2}, algorithm);
        } catch (const logic_error&) { return true; }
        return false;
    };
    auto resize = [](auto& arr) { arr.resize(100); };
    auto shrink_and_restore = [](auto& arr) {
        auto last = arr.back();
        arr.pop_back();
        arr.push_back(last);
    };
    auto grow_and_restore = [](auto& arr) {
        arr.push_back(arr[0]);
        arr.pop_back();
    };
    auto swap_buffers = [](auto& arr) {
        auto buffer = arr;
        buffer.push_back(arr[0]);
        arr.swap(buffer);
        swap(arr[0], arr[1]);
        arr.swap(buffer);
    };
    check_equal(is_rejected(resize), true, "resize");
    check_equal(is_rejected(swap_buffers), true, "swap buffers and restore");
    check_equal(is_rejected(shrink_and_restore), true, "shrink and restore");
    check_equal(is_rejected(grow_and_restore), true, "grow and restore");
}

// Characters, not bytes: skips the UTF-8 continuation bytes
auto count_characters(string_view line) -> int {
    return static_cast<int>(ranges::count_if(line, [](char byte) {
        return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U;
    }));
}

void check_frames() {
    auto swapped = record(vector<int>{2, 5, 8, 1, 4},
                          [](auto& arr) { swap(arr[1], arr[3]); });
    check_equal(swapped.frame(1, 80, 0),
                string("step 1   swap [1] and [3]          "
                       "compares 0  swaps 1  writes 0  reads 0\n"
                       " [0] ██ 2\n"
                       " [1] █ 1          <\n"
                       " [2] ████████ 8\n"
                       " [3] █████ 5      <\n"
                       " [4] ████ 4\n"),
                "frame");
    check_equal(swapped.frame(1, 20, 0),
                string("step 1   swap [1] an\n"
                       " [0] ██ 2\n"
                       " [1] █ 1          <\n"
                       " [2] ████████ 8\n"
                       " [3] █████ 5      <\n"
                       " [4] ████ 4\n"),
                "narrow frame");
    check_equal(swapped.frame(1, 80, 3).ends_with("0\n [0] ██ 2\n"
                                                  " [1] █ 1          <\n"),
                true, "only the rows around the step");
    vector<pair<int, int>> line_counts = {
        {0, 6},
        {1, 1},
        {2, 2},
        {5, 5},
        {6, 6},
        {7, 6}
    };
    for (auto [height, lines] : line_counts) {
        check_equal(ranges::count(swapped.frame(1, 80, height), '\n'), lines,
                    fmt::format("lines for height {}", height));
    }
    check_equal(swapped.frame(1, 80, 2).ends_with("\n [1] █ 1          <\n"),
                true, "height 2 shows the row of the step");

    auto compared = record(vector<int>{10, 20}, [](auto& arr) {
        auto outside = arr[1];
        (void)(arr[0] < outside);
    });
    check_equal(compared.frame(1, 80, 0).starts_with(
                    "step 1   compare [0] and outside (20) compares 1  "),
                true, "long action");

    auto text = record(vector<char>{'\n', '\t', 'a'}, [](auto&) {});
    check_equal(ranges::count(text.frame(0, 80, 0), '\n'), 4,
                "control characters stay on their line");

    auto sort_all = [](auto& nums) { insertion_sort(nums); };
    check_equal(record(vector<int>{}, sort_all).frame(0, 80, 0),
                string("start\nempty array\n"), "empty frame");

    vector<vector<int>> inputs = {
        {},
        {0, 0, 0},
        {INT_MAX, INT_MIN},
        {9, 4, 12, 1, 7, 3, 11, 6, 2, 10, 5, 8}
    };
    for (const auto& input : inputs) {
        auto trace = record(input, sort_all);
        for (int width : {1, 5, 12, 20, 40, 80}) {
            for (int height : {0, 1, 2, 5}) {
                for (size_t k = 0; k <= trace.steps(); k++) {
                    istringstream text(trace.frame(k, width, height));
                    int lines = 0;
                    int widest = 0;
                    for (string line; getline(text, line); lines++) {
                        widest = max(widest, count_characters(line));
                    }
                    auto name = fmt::format("step {} of {} in {}x{}", k, input,
                                            width, height);
                    check_equal(widest <= width, true, name + ", width");
                    check_equal(height == 0 || lines <= height, true,
                                name + ", height");
                }
            }
        }
    }
}

void self_check() {
    traces_correctly([](auto& arr) { insertion_sort(arr); });
    traces_correctly([](auto& arr) { selection_sort(arr); });
    traces_correctly([](auto& arr) { std::sort(arr.begin(), arr.end()); });
    check_recording();
    check_frames();
}

auto main() -> int {
    self_check();
    return check_result();
}
