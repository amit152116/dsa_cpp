#include "utils/logger.hpp"

#include <bits/stdc++.h>
#define FAST                          \
    ios_base::sync_with_stdio(false); \
    cin.tie(NULL)
using namespace std;

// https://www.hackerearth.com/practice/basic-programming/bit-manipulation/basics-of-bit-manipulation/tutorial/
auto main() -> int {
    // To check if given no is power of 2
    int n = 256;

    if ((n & n - 1) == 0) { print("Given no is power of 2"); }

    // All Possible Subset from Set using Bit manipulation

    vector<int> arr = {1, 2, 3, 4};
    n = arr.size();

    for (int i = 0; i < 1 << n; i++) {
        for (int j = 0; j < n; j++) {
            if (i & (1 << j)) { put(arr[j], ' '); }
        }
        print();
    }

    // Find single unique element in k times repeating element

    arr = {1, 2, 1, 2, 1, 2, 4, 4, 4, 6};
    int k = 3;
    n = arr.size();
    int no = 0;
    for (int i = 0; i < 32; i++) {
        int bits = 0;
        for (int j = 0; j < n; j++) {
            if (arr[j] & (1 << i)) { bits++; }
        }
        if (bits % 3) { no += 1 << i; }
    }
    print(no);
    return 0;
}
