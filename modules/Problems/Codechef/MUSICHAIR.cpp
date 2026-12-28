// Musical chairs with n people: counts the numbers that remove everyone but
// one.
// Idea: these are the divisors of n - 1. They come in pairs i and (n - 1) / i.
// Time: O(sqrt(n)) per test, space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto count_divisors(int n) -> int {
    int count = 0;
    for (int i = 1; static_cast<long long>(i) * i <= n; i++) {
        if (n % i == 0) { count += i == n / i ? 1 : 2; }
    }
    return count;
}

void self_check() {
    for (int n = 1; n <= 1000; n++) {
        int expected = 0;
        for (int i = 1; i <= n; i++) {
            if (n % i == 0) { expected++; }
        }
        check_equal(count_divisors(n), expected, fmt::format("n = {}", n));
    }
    check_equal(count_divisors(INT_MAX), 2, "INT_MAX is prime");
}

void demo() {
    int t = input<int>();
    while (t--) {
        print(count_divisors(input<int>() - 1));
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
