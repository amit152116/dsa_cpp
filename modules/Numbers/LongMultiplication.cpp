// Multiplies two big numbers given as decimal strings.
// Idea: multiplication by hand, every digit with every digit.
// Time: O(n * m), space: O(n + m)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto long_multiplication(string a, string b) -> string {
    int m = a.length();
    int n = b.length();
    int size = m + n;
    vector<int> result(size, 0);
    for (int i = m - 1; i >= 0; i--) {
        for (int j = n - 1; j >= 0; j--) {
            int x = (a[i] - '0') * (b[j] - '0');
            result[i + j + 1] += x;
            result[i + j] += result[i + j + 1] / 10;
            result[i + j + 1] %= 10;
        }
    }
    int i = 0;
    while (i < size && result[i] == 0) {
        i++;
    }
    string ans;
    for (; i < size; i++) {
        ans += result[i] + '0';
    }
    return ans.empty() ? "0" : ans;
}

// Multiplies by a until the last digits are a again. Returns the last digits
// after each step. For some numbers, like 10, a never comes back: then it stops
// at the first repetition.
auto last_digits_cycle(const string& a) -> vector<string> {
    vector<string> steps;
    set<string> seen;
    string b = a;
    while (seen.insert(b).second) {
        string product = long_multiplication(a, b);
        // Only the last digits matter for the next step
        size_t len = a.size();
        product.insert(0, len - min(len, product.size()), '0');
        b = product.substr(product.size() - len);
        steps.push_back(b);
    }
    return steps;
}

void self_check() {
    mt19937_64 generator(42);
    for (int i = 0; i < 5000; i++) {
        // Shift by a random amount, to get numbers of every length
        uint64_t a = generator() >> (32 + generator() % 32);
        uint64_t b = generator() >> (32 + generator() % 32);
        check_equal(long_multiplication(to_string(a), to_string(b)),
                    to_string(a * b), fmt::format("{} * {}", a, b));
    }
    check_equal(long_multiplication("0", "123"), "0", "0 * 123");

    check_equal(last_digits_cycle("2"), vector<string>{"4", "8", "6", "2"},
                "cycle of 2");
    check_equal(last_digits_cycle("0"), vector<string>{"0"}, "cycle of 0");
    check_equal(last_digits_cycle("10"), vector<string>{"00", "00"},
                "cycle of 10");
    for (int a = 1; a < 1000; a++) {
        string number = to_string(a);
        int mod = static_cast<int>(pow(10, number.size()));
        int expected = a;
        for (const auto& step : last_digits_cycle(number)) {
            expected = expected * a % mod;
            check_equal(stoi(step), expected, "last digits of " + number);
        }
    }
}

void demo() {
    auto a = input<string>("Number: ");
    auto steps = last_digits_cycle(a);
    for (const auto& step : steps) {
        print(step);
    }
    if (steps.back() == a) {
        print("Count :", steps.size());
    } else {
        print("The last digits never become", a, "again");
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
