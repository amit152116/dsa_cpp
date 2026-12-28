// Number of ordered ways to make a sum from coins.
// Idea: add up the ways for the rest after every possible first coin.
// Time: O(sum * coins), space: O(sum)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>

#include <vector>

using namespace std;

// Counts ordered ways: 1+2 and 2+1 are different
auto coin_change(int sum, vector<int> coins,
                 vector<long long int>& arr) -> long long int {
    if (sum == 0) {
        arr[sum] = 1;
        return 1;
    }
    if (sum < 0) { return 0; }
    if (arr[sum] != -1) { return arr[sum]; }
    long long int count = 0;
    for (int i = 0; i < coins.size(); i++) {
        count += coin_change(sum - coins[i], coins, arr);
    }
    arr[sum] = count;
    return count;
}

// Builds every sequence of coins, one coin at a time
auto brute_force(int sum, const vector<int>& coins) -> long long int {
    long long int count = 0;
    vector<int> open = {sum};  // what each sequence still has to add
    while (!open.empty()) {
        int rest = open.back();
        open.pop_back();
        if (rest == 0) { count++; }
        for (int coin : coins) {
            if (rest >= coin) { open.push_back(rest - coin); }
        }
    }
    return count;
}

void self_check() {
    vector<vector<int>> coin_sets = {
        {1},
        {2},
        {1, 2},
        {1, 2, 5},
        {3, 4}
    };
    for (const auto& coins : coin_sets) {
        for (int sum = 0; sum <= 18; sum++) {
            vector<long long int> arr(sum + 1, -1);
            check_equal(coin_change(sum, coins, arr), brute_force(sum, coins),
                        fmt::format("{} with {}", sum, coins));
        }
    }
    // Fibonacci number, larger than an int
    vector<long long int> arr(61, -1);
    check_equal(coin_change(60, {1, 2}, arr), 2504730781961LL, "60 with 1, 2");
}

void demo() {
    vector<int> coins = {1, 2, 5};
    int sum = 5;
    vector<long long int> arr(sum + 1, -1);
    clock_t start = 0;
    clock_t end = 0;
    start = clock();
    coin_change(sum, coins, arr);
    end = clock();
    double time_taken =
        static_cast<double>(end - start) / static_cast<double>(CLOCKS_PER_SEC);

    for (int i = 0; i < arr.size(); i++) {
        print(i, "-", arr[i]);
    }

    printfmt("{:g}\n", time_taken);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
