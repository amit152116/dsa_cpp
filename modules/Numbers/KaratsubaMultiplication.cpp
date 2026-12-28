#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

/*
    Karatsuba Multiplication
    A(x) = ax+b;
    B(x) = cx+d;
    C(x) = A(x)*B(x) = acx^2 +((a+b)(c+d)-ac-bd)x+bd
*/
auto strip_zeros(const string& num) -> string {
    size_t pos = num.find_first_not_of('0');
    return pos == string::npos ? "0" : num.substr(pos);
}

void pad_to_same_length(string& a, string& b) {
    size_t len = max(a.length(), b.length());
    a.insert(0, len - a.length(), '0');
    b.insert(0, len - b.length(), '0');
}

// Sum of two non-negative decimal strings
auto find_sum(string a, string b) -> string {
    pad_to_same_length(a, b);
    int carry = 0;
    for (int i = static_cast<int>(a.length()) - 1; i >= 0; i--) {
        int digit = (a[i] - '0') + (b[i] - '0') + carry;
        a[i] = static_cast<char>('0' + digit % 10);
        carry = digit / 10;
    }
    if (carry > 0) { a.insert(a.begin(), '1'); }
    return strip_zeros(a);
}

// Difference a - b of two non-negative decimal strings, requires a >= b
auto find_diff(string a, string b) -> string {
    pad_to_same_length(a, b);
    int borrow = 0;
    for (int i = static_cast<int>(a.length()) - 1; i >= 0; i--) {
        int digit = (a[i] - '0') - (b[i] - '0') - borrow;
        borrow = digit < 0 ? 1 : 0;
        a[i] = static_cast<char>('0' + digit + borrow * 10);
    }
    return strip_zeros(a);
}

auto karatsuba(string num1, string num2) -> string {
    pad_to_same_length(num1, num2);
    int n = num1.length();
    if (n == 1) {
        int ans = stoi(num1) * stoi(num2);
        return to_string(ans);
    }
    if (n % 2 == 1) {
        n++;
        num1 = "0" + num1;
        num2 = "0" + num2;
    }
    int half = n / 2;

    string a = num1.substr(0, half);
    string b = num1.substr(half, n);

    string c = num2.substr(0, half);
    string d = num2.substr(half, n);

    string p = karatsuba(a, c);
    string q = karatsuba(b, d);

    string r =
        find_diff(karatsuba(find_sum(a, b), find_sum(c, d)), find_sum(p, q));
    for (int i = 0; i < n; i++) {
        p += "0";
    }
    for (int i = 0; i < n / 2; i++) {
        r += "0";
    }
    string ans = find_sum(p, find_sum(r, q));
    return ans;
}

auto main() -> int {
    FAST;
    string a = "123456789";
    string b = "987654321";
    print(karatsuba(a, b));
    return 0;
}