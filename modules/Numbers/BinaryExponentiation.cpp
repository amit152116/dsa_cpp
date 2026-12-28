#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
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
        a = a * a;
        b >>= 1;
    }
    return res;
}

auto main() -> int { print(bipow(8, 15)); }
