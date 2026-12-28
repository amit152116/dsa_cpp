// Tests whether a number is prime, and lists all primes below a limit.
// Idea: primes above 3 are 6k - 1 or 6k + 1, so only try those divisors.
// Time: O(sqrt(n)), sieve O(n log log n), space: O(1), sieve O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto primality_test_naive(long int n) -> bool {
    if (n == 2 || n == 3) { return true; }
    if (n < 2 || n % 2 == 0 || n % 3 == 0) { return false; }
    long int root = sqrt(n);
    for (long int i = 5; i <= root; i += 6) {
        if (n % i == 0) { return false; }
        if (n % (i + 2) == 0) { return false; }
    }
    return true;
}

// Returns all primes less than n
auto sieve_eratosthenes(int n) -> vector<int> {
    /*
        Time Complexity: O(n*log(log(n)))
        Auxiliary Space: O(n)
    */
    vector<int> primes;
    vector<bool> composite(max(n, 0));
    for (int i = 2; i < n; i++) {
        if (composite[i]) { continue; }
        primes.push_back(i);
        for (long int j = static_cast<long int>(i) * i; j < n; j += i) {
            composite[j] = true;
        }
    }
    return primes;
}

auto is_palindrome(int n) -> bool {
    string a = to_string(n);
    int start = 0;
    int end = a.length() - 1;
    while (start < end) {
        if (a[start++] != a[end--]) { return false; }
    }
    return true;
}

void self_check() {
    const int limit = 20000;
    vector<int> expected;
    for (int n = -5; n < limit; n++) {
        bool prime = n >= 2;
        for (int i = 2; i * i <= n && prime; i++) {
            prime = n % i != 0;
        }
        if (prime) { expected.push_back(n); }
        check_equal(primality_test_naive(n), prime, fmt::format("prime {}", n));

        string digits = to_string(n);
        string reversed(digits.rbegin(), digits.rend());
        check_equal(is_palindrome(n), digits == reversed,
                    fmt::format("palindrome {}", n));
    }
    check_equal(sieve_eratosthenes(limit) == expected, true, "sieve");
    check_equal(sieve_eratosthenes(2).size(), 0U, "primes less than 2");
    check_equal(primality_test_naive(999999000001), true, "999999000001");
    check_equal(primality_test_naive(999983L * 999983L), false, "999983^2");
}

void demo() {
    print("Primes less than 100 are :",
          fmt::join(sieve_eratosthenes(100), " "));

    long int n = INTMAX_MAX;
    print(n);
    long int k = n / 6 + (n % 6 == 5 ? 1 : 0);
    while (k > 0) {
        for (long int candidate : {6 * k + 1, 6 * k - 1}) {
            if (primality_test_naive(candidate)) {
                print(candidate, "is a Prime No.");
                // break;
            }
        }
        k--;
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
