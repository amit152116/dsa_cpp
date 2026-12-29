// Sorts by splitting around a random pivot.
// Idea: put smaller elements to the left and larger ones to the right, then
// sort both sides.
// Time: O(n log n) on average, O(n^2) in the worst case
// Space: O(log n) on average

#include "utils/check.hpp"
#include "utils/trace.hpp"

#include <bits/stdc++.h>
using namespace std;

template <typename T>
auto partition(vector<T>& arr, int start, int end) -> int {
    int i = start - 1;
    T pivot = arr[end];
    for (int j = start; j < end; j++) {
        if (arr[j] < pivot) {
            i++;
            swap(arr[i], arr[j]);
        }
    }
    swap(arr[i + 1], arr[end]);
    return i + 1;
}

template <typename T>
void quick_sort(vector<T>& arr, int start, int end) {
    if (start < end) {
        int random = start + rand() % (end - start + 1);
        swap(arr[end], arr[random]);
        int pivot = partition(arr, start, end);

        quick_sort(arr, start, pivot - 1);
        quick_sort(arr, pivot + 1, end);
    }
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

    auto sort_all = [](auto& nums) {
        quick_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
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
    auto sort_all = [](auto& nums) {
        quick_sort(nums, 0, static_cast<int>(nums.size()) - 1);
    };
    sorts_correctly(sort_all);
    traces_correctly(sort_all);
    check_frames();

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

void demo() {
    replay(vector<int>{9, 4, 12, 1, 7, 3, 11, 6, 2, 10, 5, 8}, [](auto& arr) {
        quick_sort(arr, 0, static_cast<int>(arr.size()) - 1);
    });
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
