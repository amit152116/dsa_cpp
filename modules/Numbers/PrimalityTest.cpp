#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

auto primality_test_naive(long int n) -> bool {
    if (n == 2 || n == 3) {
        cout << n << " is a Prime No." << '\n';
        return true;
    }
    if (n < 2 || n % 2 == 0 || n % 3 == 0) { return false; }
    long int root = sqrt(n);
    for (long int i = 5; i <= root; i += 6) {
        if (n % i == 0) { return false; }
        if (n % (i + 2) == 0) { return false; }
    }

    cout << n << " is a Prime No." << '\n';
    return true;
}

void sieve_eratosthenes(int n) {
    /*
        Time Complexity: O(n*log(log(n)))
        Auxiliary Space: O(n)
    */
    int count = 0;
    vector<int> prime(n);
    cout << "Primes less than " << n << " are :" << '\n';
    for (int i = 2; i < n; i++) {
        if (prime[i] == 0) {
            cout << i << " ";
            count++;
            for (long int j = static_cast<long int>(i) * i; j < n; j += i) {
                prime[j] = 1;
            }
        }
    }
    cout << '\n' << "No. of Primes : " << count << '\n';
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

auto main() -> int {
    FAST;
    long int n = INTMAX_MAX;
    cout << n << '\n';
    long int k = n / 6 + (n % 6 == 5 ? 1 : 0);
    while (k > 0) {
        if (primality_test_naive(6 * k + 1)) {
            // break;
        }
        if (primality_test_naive(6 * k - 1)) {
            // break;
        }
        k--;
    }
    // sieve_eratosthenes(n);
}