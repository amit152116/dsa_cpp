// Divides a big number, given as a decimal string, by a small one.
// Idea: division by hand, from the first digit to the last.
// Time: O(n), space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// Divides a decimal string by a positive number of up to 17 digits.
// Returns {quotient, remainder}.
auto long_division(const string& number,
                   long int divisor) -> pair<string, long int> {
    string ans;
    long int temp = 0;
    for (char digit : number) {
        temp = temp * 10 + (digit - '0');
        // Skip zeros at the start of the quotient
        if (temp >= divisor || !ans.empty()) {
            ans += static_cast<char>('0' + temp / divisor);
        }
        temp %= divisor;
    }
    if (ans.empty()) { ans = "0"; }
    return {ans, temp};
}

void self_check() {
    mt19937_64 generator(42);
    for (int i = 0; i < 5000; i++) {
        // Shift by a random amount, to get numbers of every length
        uint64_t number = generator() >> generator() % 64;
        long int divisor =
            1 + static_cast<long int>(generator() >> (8 + generator() % 56));
        auto [quotient, remainder] = long_division(to_string(number), divisor);
        auto name = fmt::format("{} / {}", number, divisor);
        check_equal(quotient, to_string(number / divisor), name);
        check_equal(remainder, static_cast<long int>(number % divisor),
                    name + " remainder");
    }
}

void demo() {
    auto [quotient, remainder] = long_division("3132313231", 31);
    print(remainder);
    print(quotient);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
