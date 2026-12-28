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
auto find_sum(const string& a, const string& b) -> string {}

auto find_diff(const string& a, const string& b) -> string {}

auto karatsuba(string num1, string num2) -> string {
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
    cout << karatsuba(a, b);
    return 0;
}