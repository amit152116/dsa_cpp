// Computes a^b, recursively and iteratively.
// Idea: square a and halve b, so every bit of b takes one step.
// Time: O(log b), space: O(1) iteratively, O(log b) recursively

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

/*
* Appplications :

    1.  Effective computation of large exponents modulo a number.

*/
auto bipow(long long int a, long long int b) -> long long {
    if (b == 0) { return 1; }
    long long res = bipow(a, b / 2);
    if (b & 1) { return res * res * a; }
    return res * res;
}

auto bipow2(long long int a, long long int b) -> long long {
    long long int res = 1;
    while (b > 0) {
        if (b & 1) { res *= a; }
        b >>= 1;
        if (b > 0) { a = a * a; }  // not after the last bit: it could overflow
    }
    return res;
}

void self_check() {
    for (long long a = -10; a <= 10; a++) {
        long long expected = 1;
        for (int b = 0; b <= 18; b++) {  // 10^18 still fits
            check_equal(bipow(a, b), expected, fmt::format("{}^{}", a, b));
            check_equal(bipow2(a, b), expected,
                        fmt::format("{}^{} (iterative)", a, b));
            if (b < 18) { expected *= a; }
        }
    }
}

void demo() { print(bipow(8, 15)); }

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
