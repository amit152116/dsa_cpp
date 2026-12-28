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

// Sorts with several thresholds. Returns the time of the last one.
auto benchmark_parallel(const std::vector<int>& numbers) -> double {
    auto n_threads = std::thread::hardware_concurrency();  // e.g., 8
    print("No. of threads :", n_threads);
    print("Threshold :", numbers.size() / n_threads);  // size per thread

    double duration = 0;
    for (int threshold : {262144, 65536, 131072, 524288, 1048576}) {
        std::vector<int> buffer = numbers;
        std::vector<int> arr = numbers;

        print("Threshold : ", threshold);
        Benchmark bench("Parallel Sort");
        parallel_merge_sort(arr, buffer, 0, arr.size() - 1, threshold);
        duration = bench.elapsed();
    }
    return duration;
}

void benchmark_std_sort(std::vector<int> arr) {
    Benchmark bench("std::Sort with Parallelism");
    std::sort(std::execution::par, arr.begin(), arr.end());
}

auto benchmark_single_thread(std::vector<int> arr) -> double {
    std::vector<int> buffer = arr;
    Benchmark bench("Sort");
    merge_sort(arr, buffer, 0, arr.size() - 1);
    return bench.elapsed();
}

void demo() {
    auto numbers = generate_random_nums(20000000, 1243);
    double thread_duration = benchmark_parallel(numbers);
    benchmark_std_sort(numbers);
    double duration = benchmark_single_thread(numbers);

    auto percent = (duration - thread_duration) * 100.0 / thread_duration;
    printfmt("Parallel mergeSort is {:.2f}% faster than mergeSort\n", percent);

    for (int i = 0; i < 100; i++) {
        printfmt("{}, ", numbers[i]);
    }
    print();
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
