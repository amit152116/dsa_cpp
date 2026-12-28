// Largest sum of a contiguous subarray (Kadane), also for a circular array.
// Idea: extend the current sum, or start again once it is worse than nothing.
// Time: O(n), space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto kadane(vector<int> arr, int n) -> int {
    int sum = 0;
    int max_sum = INT_MIN;

    for (int i = 0; i < n; i++) {
        // Best sum ending at i: extend the previous subarray or start here
        sum = max(arr[i], sum + arr[i]);
        max_sum = max(max_sum, sum);
    }
    return max_sum;
}

/*
    Case 1: The elements that contribute to the maximum sum are
            arranged such that no wrapping is there.
            Kadane’s algorithm will produce the result.

    Case 2: The elements which contribute to the maximum sum are
            arranged such that wrapping is there. In this case,
            we change wrapping to non-wrapping. Let us see how.
            Wrapping of contributing elements implies non-wrapping
            of non-contributing elements, so find out the sum of
            non-contributing elements and subtract this sum from
            the total sum. To find out the sum of non-contributions,
            invert the sign of each element and then run Kadane’s algorithm.
        Our array is like a ring and we have to eliminate the maximum continuous
        negative that implies maximum continuous positive in the inverted
   arrays. Finally, we compare the sum obtained in both cases and return the
   maximum of the two sums.
*/
auto circular_kadane(vector<int> arr, int n) -> int {
    int non_wraping_sum = kadane(arr, n);
    int total_sum = 0;
    for (int i = 0; i < n; i++) {
        total_sum += arr[i];
        arr[i] = -arr[i];
    };
    int wraping_sum = total_sum + kadane(arr, n);
    // If every element is negative, wrapping would mean an empty subarray
    int max_sum = non_wraping_sum < 0 ? non_wraping_sum
                                      : max(wraping_sum, non_wraping_sum);
    return max_sum;
}

// Tries every subarray, wrapping around the end if circular is true
auto brute_force(const vector<int>& arr, bool circular) -> int {
    int n = arr.size();
    int best = INT_MIN;
    for (int start = 0; start < n; start++) {
        int sum = 0;
        int max_length = circular ? n : n - start;
        for (int length = 0; length < max_length; length++) {
            sum += arr[(start + length) % n];
            best = max(best, sum);
        }
    }
    return best;
}

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 1000; i++) {
        int n = 1 + generator() % 10;
        // Every third array has only negative numbers
        int offset = i % 3 == 0 ? 21 : 10;
        vector<int> arr(n);
        for (auto& num : arr) {
            num = static_cast<int>(generator() % 21) - offset;
        }
        check_equal(kadane(arr, n), brute_force(arr, false),
                    fmt::format("max sum of {}", arr));
        check_equal(circular_kadane(arr, n), brute_force(arr, true),
                    fmt::format("max circular sum of {}", arr));
    }
}

void demo() {
    vector<int> arr = {-2, 1, -3, 4, -1, 2, 1, -5, 4};

    int n = arr.size();
    print("Max Sum Subarray", kadane(arr, n));

    print("MAX Circular Sum Subarray", circular_kadane(arr, n));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
