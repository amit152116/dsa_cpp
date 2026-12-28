// Finds every match of a pattern in a text.
// Idea: compare hashes first. The hash of the next window follows from the last
// one in O(1).
// Time: O(n + m) on average, space: O(n)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// https://chat.openai.com/share/33006054-0c84-44c9-8656-d27a5896321c

/*
There is a really easy trick to get better probabilities. We can just compute
two different hashes for each string (by using two different p, and/or different
m, and compare these pairs instead. If m  is about   10^9 for each of the two
hash functions than this is more or less equivalent as having one hash function
with   m ≈ 10^18 . When comparing 10^6  strings with each other, the probability
that at least one collision happens is now reduced to ≈10^-6 .
*/

// Returns the start index of every match
auto rabin_karp(const string& text, const string& pattern) -> vector<size_t> {
    vector<size_t> matches;
    if (pattern.size() > text.size()) { return matches; }

    long long p = 31;
    long long mod = 1e9 + 7;

    vector<long long> power(text.size(), 1);
    for (size_t i = 1; i < text.size(); i++) {
        power[i] = (power[i - 1] * p) % mod;
    }

    //  Finding hash of text
    vector<long long> hash(text.size() + 1, 0);
    for (size_t i = 0; i < text.size(); i++) {
        hash[i + 1] = (hash[i] + (text[i] - 'a' + 1) * power[i]) % mod;
    }

    //  Finding Pattern hash
    long long target_hash = 0;
    for (size_t i = 0; i < pattern.size(); i++) {
        target_hash = (target_hash + (pattern[i] - 'a' + 1) * power[i]) % mod;
    }

    //  Searching Same Hash
    int n = pattern.size();
    for (size_t i = 0; i < text.size() - n + 1; i++) {
        long long cur_hash = (hash[i + n] + mod - hash[i]) % mod;
        if (cur_hash == (target_hash * power[i]) % mod) {
            matches.push_back(i);
        }
    }

    return matches;
}

void self_check() {
    mt19937 generator(42);
    auto random_string = [&generator](int length) {
        string str;
        for (int i = 0; i < length; i++) {
            str += static_cast<char>('a' + generator() % 2);
        }
        return str;
    };
    for (int i = 0; i < 1000; i++) {
        string text = random_string(generator() % 30);
        string pattern = random_string(1 + generator() % 5);
        vector<size_t> expected;
        for (size_t pos = text.find(pattern); pos != string::npos;
             pos = text.find(pattern, pos + 1)) {
            expected.push_back(pos);
        }
        check_equal(rabin_karp(text, pattern), expected,
                    fmt::format("{} in {}", pattern, text));
    }
}

void demo() {
    string text = "geeksforgeeks";
    string pattern = "geeks";
    for (size_t i : rabin_karp(text, pattern)) {
        print(i, "->", i + pattern.size());
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
