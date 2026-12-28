#include <bits/stdc++.h>
using namespace std;

auto main() -> int {
    // your code goes here
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
    int t = 0;
    cin >> t;
    while (t--) {
        int x = 0;
        int y = 0;
        int a = 0;
        int b = 0;
        int k = 0;
        cin >> x >> y >> a >> b >> k;
        if (x == y && a == b) {
            cout << "SAME PRICE" << '\n';
            continue;
        }
        x += a * k;
        y += b * k;
        if (x > y) {
            cout << "PETROL" << '\n';

        } else if (x < y) {
            cout << "DIESEL" << '\n';
            continue;
        } else {
            cout << "SAME PRICE" << '\n';
            continue;
        }
    }
    return 0;
}
