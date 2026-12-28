#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <algorithm>
#include <climits>
#include <random>
#include <string>

using namespace std;

// Returns 0 if the reversed number does not fit into an int
auto reverse_number(int n) -> int {
    int rev = 0;
    while (n != 0) {
        int remainder = n % 10;  // negative if n is negative
        if (rev > INT_MAX / 10 || (rev == INT_MAX / 10 && remainder > 7)) {
            return 0;
        }
        if (rev < INT_MIN / 10 || (rev == INT_MIN / 10 && remainder < -8)) {
            return 0;
        }
        n = n / 10;
        rev = rev * 10 + remainder;
    }
    return rev;
}

// Reverses the digits as text
auto brute_force(int n) -> int {
    string digits = to_string(abs(static_cast<long long>(n)));
    reverse(digits.begin(), digits.end());
    long long rev = stoll(digits) * (n < 0 ? -1 : 1);
    return rev < INT_MIN || rev > INT_MAX ? 0 : static_cast<int>(rev);
}

void self_check() {
    mt19937 generator(42);
    for (int n : {0, 5, -5, 120, INT_MAX, INT_MIN, 1463847412, 2147447412}) {
        check_equal(reverse_number(n), brute_force(n), fmt::format("{}", n));
    }
    for (int i = 0; i < 20000; i++) {
        int n = static_cast<int>(generator()) >> generator() % 32;
        check_equal(reverse_number(n), brute_force(n), fmt::format("{}", n));
    }
}

auto main(int argc, char* argv[]) -> int {
    self_check();
    // ctest passes --check, to skip the demo, which waits for input
    if (check_result() != 0 || (argc > 1 && string(argv[1]) == "--check")) {
        return check_result();
    }

    print(reverse_number(input<int>("Number: ")));
    return 0;
}
