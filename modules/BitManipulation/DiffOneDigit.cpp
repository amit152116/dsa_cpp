// Highest and lowest set bit of a number, and its binary form.
// Idea: n & -n keeps only the lowest set bit. log2 gives the position of a bit.
// Time: O(1), space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <algorithm>
#include <bitset>
#include <climits>
#include <cmath>
#include <random>
#include <string>
using namespace std;

// Binary digits of a non-negative number, lowest bit first
auto bits(int no) -> string {
    string result;
    while (no > 0) {
        result += static_cast<char>('0' + no % 2);
        no = no >> 1;
    }
    return result;
}

// Positions, counted from 0. The number must be positive.
auto rightmost_bit(int no) -> int { return log2(no & -no); }

auto leftmost_bit(int no) -> int { return log2(no); }

void self_check() {
    mt19937 generator(42);
    for (int i = 0; i < 10000; i++) {
        int no = 1 + (generator() >> 1 >> generator() % 31) % INT_MAX;
        string digits = bitset<32>(no).to_string();
        reverse(digits.begin(), digits.end());
        auto name = to_string(no);
        int last = digits.rfind('1');
        check_equal(rightmost_bit(no), digits.find('1'), "lowest bit " + name);
        check_equal(leftmost_bit(no), last, "highest bit " + name);
        check_equal(bits(no), digits.substr(0, last + 1), "bits of " + name);
    }
    check_equal(leftmost_bit(INT_MAX), 30, "highest bit of INT_MAX");
}

void demo() {
    int number = 608;
    int number2 = 108;
    print(bits(number));
    print(bits(number2));
    print(bits(abs(number - number2)));

    int ans = number ^ number2;
    print(bits(ans));
    int and_bit = number & number2;
    print(bits(and_bit));
    print(ans, and_bit);
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
