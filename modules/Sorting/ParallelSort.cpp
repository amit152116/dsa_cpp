// Merge sort on several threads, compared with one thread and std::sort.
// Idea: sort both halves at the same time, until they are small enough for one
// thread.
// Time: O(n log n) work, space: O(n)

#include "utils/benchmark.hpp"
#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include "bits/stdc++.h"
#include <cmath>
#include <execution>

void merge(std::vector<int>& src, std::vector<int>& dest, int start, int mid,
           int end) {
    int i = start;
    int j = mid + 1;
    int k = start;

    while (i <= mid && j <= end) {
        if (src[i] <= src[j]) {
            dest[k++] = src[i++];
        } else {
            dest[k++] = src[j++];
        }
    }
    while (i <= mid) {
        dest[k++] = src[i++];
    }
    while (j <= end) {
        dest[k++] = src[j++];
    }
}

void merge_sort(std::vector<int>& src, std::vector<int>& dest, int start,
                int end) {
    if (start < end) {
        int mid = start + ((end - start) / 2);
        merge_sort(dest, src, start, mid);
        merge_sort(dest, src, mid + 1, end);

        // Merge from src into dest
        merge(src, dest, start, mid, end);
    }
}

void parallel_merge_sort(std::vector<int>& src, std::vector<int>& dest,
                         int start, int end, int threshold) {
    // Threshold for switching to single-threaded sort
    if (end - start < threshold) {
        merge_sort(src, dest, start, end);
        return;
    }

    int mid = start + ((end - start) / 2);

    std::thread right_thread(parallel_merge_sort, std::ref(dest), std::ref(src),
                             mid + 1, end, threshold);

    parallel_merge_sort(dest, src, start, mid, threshold);

    right_thread.join();

    merge(src, dest, start, mid, end);
}

// Sorts with small thresholds, so that short arrays also use several threads
void self_check() {
    auto sort_with = [](int threshold) {
        return [threshold](std::vector<int>& nums) {
            std::vector<int> src = nums;
            parallel_merge_sort(src, nums, 0, static_cast<int>(nums.size()) - 1,
                                threshold);
        };
    };
    sorts_correctly(sort_with(1000));
    sorts_correctly(sort_with(25));
}

void demo() {
    using Numbers = std::vector<int>;

    // This benchmark is about threads, so they are not limited. merge_sort
    // needs up to a second in a Debug build.
    Benchmark<Numbers, Numbers> benchmark(
        {.max_run = 2, .threads = 0, .seed = 4});

    // Every sort gets the numbers and a buffer, which is not timed
    auto with_buffer = [](const Numbers& nums) {
        return std::pair(nums, nums);
    };
    benchmark.add(
        "merge_sort", with_buffer, [](auto& arrays, const auto& nums) {
            auto& [src, dest] = arrays;
            merge_sort(src, dest, 0, static_cast<int>(nums.size()) - 1);
            return std::move(dest);
        });
    // Smaller parts than the threshold are sorted by one thread
    for (int threshold : {16384, 65536, 262144, 1048576}) {
        benchmark.add(fmt::format("threshold {}", threshold), with_buffer,
                      [threshold](auto& arrays, const auto& nums) {
                          auto& [src, dest] = arrays;
                          parallel_merge_sort(src, dest, 0,
                                              static_cast<int>(nums.size()) - 1,
                                              threshold);
                          return std::move(dest);
                      });
    }
    benchmark.add("std::sort(par)", with_buffer, [](auto& arrays, const auto&) {
        std::sort(std::execution::par, arrays.first.begin(),
                  arrays.first.end());
        return std::move(arrays.first);
    });

    print("No. of threads:", std::thread::hardware_concurrency());
    print(benchmark.over_inputs(1'000'000,
                                {
                                    {"random",   random_numbers()             },
                                    {"random2",  random_numbers({.max = 9999})},
                                    {"sorted",   sorted_numbers()             },
                                    {"reversed", reversed_numbers()           },
    }));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
