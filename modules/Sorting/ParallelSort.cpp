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
auto self_check() -> bool {
    auto sort_with = [](int threshold) {
        return [threshold](std::vector<int>& nums) {
            std::vector<int> src = nums;
            parallel_merge_sort(src, nums, 0, static_cast<int>(nums.size()) - 1,
                                threshold);
        };
    };
    return sorts_correctly(sort_with(1000)) && sorts_correctly(sort_with(25));
}

auto main(int argc, char* argv[]) -> int {
    if (!self_check()) { return 1; }
    // ctest passes --check, to skip the benchmark on 20 million numbers
    if (argc > 1 && std::string(argv[1]) == "--check") { return 0; }

    auto master_arr = generate_random_nums(20000000, 1243);

    std::vector<int> result;
    double thread_duration = NAN;
    double duration = 0.0;

    {
        auto n_threads = std::thread::hardware_concurrency();  // e.g., 8
        auto threshold = master_arr.size() / (n_threads);  // size per thread
        std::cout << "No. of threads : " << n_threads << '\n';
        std::cout << "Threshold : " << threshold << '\n';

        std::vector<int> thresholds = {262144, 65536, 131072, 524288, 1048576};

        for (int threshold : thresholds) {
            std::vector<int> buffer = master_arr;
            std::vector<int> arr = master_arr;

            print("Threshold : ", threshold);
            Benchmark bench("Parallel Sort");
            parallel_merge_sort(arr, buffer, 0, arr.size() - 1, threshold);
            thread_duration = bench.elapsed();
        }
        {
            std::vector<int> arr = master_arr;
            Benchmark bench("std::Sort with Parallelism");
            std::sort(std::execution::par, arr.begin(), arr.end());
        }
    }

    {
        std::vector<int> arr = master_arr;
        std::vector<int> buffer = master_arr;
        Benchmark bench("Sort");
        merge_sort(arr, buffer, 0, arr.size() - 1);
        duration = bench.elapsed();
    }

    auto percent = (duration - thread_duration) * 100.0 / thread_duration;

    std::cout << "Parallel mergeSort is " << percent
              << "% faster than mergeSort" << '\n';

    for (int i = 0; i < 100; i++) {
        fmt::print("{}, ", master_arr[i]);
    }
    return 0;
}
