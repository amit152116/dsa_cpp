// Tells which price is higher, petrol or diesel, after k months.
// Idea: a price that starts at x and grows by a per month is x + a * k.
// Time: O(1) per test, space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

auto higher_price(long long petrol, long long diesel, long long petrol_growth,
                  long long diesel_growth, long long k) -> string {
    petrol += petrol_growth * k;
    diesel += diesel_growth * k;
    if (petrol == diesel) { return "SAME PRICE"; }
    return petrol > diesel ? "PETROL" : "DIESEL";
}

void self_check() {
    check_equal(higher_price(1, 1, 1, 1, 1), "SAME PRICE", "same prices");
    check_equal(higher_price(1, 2, 2, 1, 1), "SAME PRICE", "petrol catches up");
    check_equal(higher_price(1, 2, 2, 1, 2), "PETROL", "petrol overtakes");
    check_equal(higher_price(2, 1, 1, 2, 2), "DIESEL", "diesel overtakes");
    check_equal(higher_price(2, 1, 5, 9, 0), "PETROL", "no months");
    check_equal(higher_price(1, 1, 1000000000, 1, 1000000000), "PETROL",
                "no overflow");
}

void demo() {
    int t = input<int>();
    while (t--) {
        int x = 0;
        int y = 0;
        int a = 0;
        int b = 0;
        int k = 0;
        input_to(x, y, a, b, k);
        print(higher_price(x, y, a, b, k));
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
