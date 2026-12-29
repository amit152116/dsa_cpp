// Fewest coins that add up to a sum.
// Idea: the best for a sum is one coin plus the best for the rest.
// Time: O(sum * coins), space: O(sum)

#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/recursion.hpp"

#include <bits/stdc++.h>

#include <ctime>
using namespace std;

// ----------------------------------------------       Plain recursion
// ----------------------------------------------
// Solves the same sums again and again: O(coins^sum) calls
auto min_coin_plain(int sum, const vector<int>& coins) -> int {
    TRACE_CALL(sum);
    if (sum == 0) { return TRACE_RETURN(0); }
    if (sum < 0) { return TRACE_RETURN(INT_MAX); }
    int mini = INT_MAX;
    for (int coin : coins) {
        int ans = min_coin_plain(sum - coin, coins);
        if (ans != INT_MAX) { mini = min(mini, 1 + ans); }
    }
    return TRACE_RETURN(mini);
}

// ----------------------------------------------       Memoization
// ----------------------------------------------
auto min_coin(int sum, vector<int>& coins, vector<int>& dp) -> int {
    TRACE_CALL(sum);
    if (sum == 0) {
        dp[sum] = 0;
        return TRACE_RETURN(0);
    }
    if (sum < 0) { return TRACE_RETURN(INT_MAX); }
    if (dp[sum] != -1) { return TRACE_RETURN(dp[sum]); }
    int mini = INT_MAX;
    for (auto it : coins) {
        int ans = min_coin(sum - it, coins, dp);
        if (ans != INT_MAX) { mini = min(mini, 1 + ans); }
    }
    dp[sum] = mini;  // also if it is impossible, to not try it again

    return TRACE_RETURN(mini);
}

// -----------------------------------------------      Tabulation
// ------------------------------------------------
auto min_coin_tab(int sum, const vector<int>& coins) -> int {
    vector<int> dp = vector(sum + 1, INT_MAX);
    dp[0] = 0;
    for (int i = 1; i <= sum; i++) {
        for (int coin : coins) {
            if (i - coin < 0 || dp[i - coin] == INT_MAX) { continue; }
            dp[i] = min(dp[i], 1 + dp[i - coin]);
        }
    }
    return dp[sum];
}

// Breadth-first search: how many coins until sum is reached
auto brute_force(int sum, const vector<int>& coins) -> int {
    set<int> sums = {0};
    for (int count = 0; !sums.empty(); count++) {
        if (sums.contains(sum)) { return count; }
        set<int> next;
        for (int reached : sums) {
            for (int coin : coins) {
                if (reached + coin <= sum) { next.insert(reached + coin); }
            }
        }
        sums = next;
    }
    return INT_MAX;
}

// ------------------------ Checks of utils/recursion.hpp ----------------------

auto fib(int n) -> int {
    TRACE_CALL(n);
    if (n < 2) { return TRACE_RETURN(n); }
    return TRACE_RETURN(fib(n - 1) + fib(n - 2));
}

// Without TRACE_RETURN. f(0) throws, f(2) catches and calls fib(0).
void fail(int n) {
    TRACE_CALL(n);
    if (n == 0) { throw runtime_error("fail"); }
    try {
        fail(n - 1);
    } catch (const runtime_error&) {
        if (n != 2) { throw; }
        fib(0);
    }
}

// The destructor of `last` calls fib(1) while the exception passes
void throw_with_cleanup() {
    TRACE_CALL();

    struct Cleanup {
        ~Cleanup() { fib(1); }
    };

    Cleanup last;
    throw runtime_error("fail");
}

void many_calls(int n) {
    TRACE_CALL();
    for (int i = 1; i < n; i++) {
        fib(0);
    }
}

auto echo(const string& text) -> string {
    TRACE_CALL(text);
    return TRACE_RETURN(text);
}

void deep(int n) {
    TRACE_CALL(n);
    if (n > 0) { deep(n - 1); }
}

void two_texts(const string& a, const string& b) { TRACE_CALL(a, b); }

auto all_steps(const CallTrace& calls) -> vector<string> {
    vector<string> texts;
    for (size_t k = 1; k <= calls.steps(); k++) {
        texts.push_back(calls.step_text(k));
    }
    return texts;
}

void check_recording() {
    check_equal(
        all_steps(record_calls([] { fib(2); })),
        vector<string>{"call fib(2)", "call fib(1)", "return fib(1) = 1",
                       "call fib(0)", "return fib(0) = 0", "return fib(2) = 1"},
        "steps of fib(2)");

    auto calls = record_calls([] { fib(4); });
    check_equal(calls.total(), 9U, "calls of fib(4)");
    check_equal(calls.different(), 5U, "different calls of fib(4)");
    check_equal(calls.steps(), 18U, "two steps per call");

    check_equal(
        all_steps(record_calls([] { fail(2); })),
        vector<string>{"call fail(2)", "call fail(1)", "call fail(0)",
                       "throw from fail(0)", "throw from fail(1)",
                       "call fib(0)", "return fib(0) = 0", "return fail(2)"},
        "caught exception");
    check_equal(
        all_steps(record_calls([] {
            try {
                throw_with_cleanup();
            } catch (const runtime_error&) {}
        })),
        vector<string>{"call throw_with_cleanup()", "call fib(1)",
                       "return fib(1) = 1", "throw from throw_with_cleanup()"},
        "call while an exception passes");

    bool passed = false;
    try {
        record_calls([] { fail(1); });
    } catch (const runtime_error&) { passed = true; }
    check_equal(passed, true, "uncaught exception passes through");
    check_equal(record_calls([] { fib(1); }).steps(), 2U, "clean after it");

    auto is_too_long = [](auto function) {
        try {
            record_calls(function);
        } catch (const length_error&) { return true; }
        return false;
    };
    check_equal(is_too_long([] { many_calls(10'000); }), false, "10,000 calls");
    check_equal(is_too_long([] { many_calls(10'001); }), true, "one more");
    check_equal(is_too_long([] {
                    try {
                        many_calls(10'001);
                    } catch (const length_error&) {}
                }),
                true, "one more, caught by the algorithm");
}

void check_tree() {
    auto calls = record_calls([] { fib(4); });
    check_equal(calls.frame(9, 80, 0),
                string("step 9   call fib(1)               "
                       "calls 6  repeated 1  depth 3\n"
                       " fib(4)\n"
                       " ├── fib(3)\n"
                       " │   ├── fib(2) = 1\n"
                       " │   │   ├── fib(1) = 1\n"
                       " │   │   └── fib(0) = 0\n"
                       " │   └── fib(1)  repeated   <\n"),
                "step 9");
    check_equal(calls.frame(18, 80, 0),
                string("step 18   return fib(4) = 3         "
                       "calls 9  repeated 4  depth 1\n"
                       " fib(4) = 3                     <\n"
                       " ├── fib(3) = 2\n"
                       " │   ├── fib(2) = 1\n"
                       " │   │   ├── fib(1) = 1\n"
                       " │   │   └── fib(0) = 0\n"
                       " │   └── fib(1) = 1  repeated\n"
                       " └── fib(2) = 1  repeated\n"
                       "     ├── fib(1) = 1  repeated\n"
                       "     └── fib(0) = 0  repeated\n"),
                "finished tree");

    vector<pair<int, int>> line_counts = {
        {0, 7},
        {1, 1},
        {2, 2},
        {6, 6},
        {7, 7},
        {8, 7}
    };
    for (auto [height, lines] : line_counts) {
        auto name = fmt::format("height {}", height);
        check_equal(ranges::count(calls.frame(9, 80, height), '\n'), lines,
                    name);
        check_equal(calls.frame(0, 80, height), string("start\n"),
                    name + ", start");
    }
    check_equal(calls.frame(9, 80, 2).ends_with(
                    "depth 3\n │   └── fib(1)  repeated   <\n"),
                true, "height 2 shows the current call");

    auto failed = record_calls([] { fail(2); });
    check_equal(failed.frame(4, 80, 0),
                string("step 4   throw from fail(0)        "
                       "calls 3  repeated 0  depth 3\n"
                       " fail(2)\n"
                       " ├── fail(1)\n"
                       " │   └── fail(0) threw   <\n"),
                "tree right after the throw");
    check_equal(failed.frame(8, 80, 0),
                string("step 8   return fail(2)            "
                       "calls 4  repeated 0  depth 1\n"
                       " fail(2)                 <\n"
                       " ├── fail(1) threw\n"
                       " │   └── fail(0) threw\n"
                       " └── fib(0) = 0\n"),
                "tree after the catch");

    // Exactly two lines: the newlines and tabs are shown as text
    auto escaped = record_calls([] { echo("a\n\tb"); });
    check_equal(escaped.frame(2, 80, 0),
                string("step 2   return echo(a\\n\\tb) = a\\n\\tb "
                       "calls 1  repeated 0  depth 1\n"
                       " echo(a\\n\\tb) = a\\n\\tb   <\n"),
                "escaped argument and result");

    // Every call is one level deeper, also where the rows are cut
    auto chain = record_calls([] { deep(6); });
    check_equal(chain.frame(14, 20, 0).ends_with("\n └── deep(5)\n"
                                                 "     └── deep(4)\n"
                                                 "         └── deep(3)\n"
                                                 "             └── dee\n"
                                                 "                 └──\n"
                                                 "                    \n"),
                true, "deep calls in a narrow window");

    // A control character of two bytes, bytes that are no UTF-8, and valid text
    auto odd_bytes = record_calls([] { echo("\xc2\x9b|\x80|\xe2\x82|é█"); });
    check_equal(odd_bytes.step_text(1),
                string("call echo(\\xc2\\x9b|\\x80|\\xe2\\x82|é█)"),
                "odd bytes are escaped");

    // The same text on the screen, but different arguments
    auto similar = record_calls([] {
        two_texts("a, b", "c");
        two_texts("a", "b, c");
        two_texts("\n", "");
        two_texts("\\n", "");
        two_texts("a", "b, c");
    });
    check_equal(similar.different(), 4U, "similar arguments are different");

    // Characters, not bytes: skips the UTF-8 continuation bytes
    auto is_character = [](char byte) {
        return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U;
    };
    auto long_name = record_calls([] { echo(string(200, 'a')); });
    for (const auto& trace : {calls, failed, long_name}) {
        for (int width : {1, 5, 12, 20, 40, 80}) {
            for (size_t k = 0; k <= trace.steps(); k++) {
                istringstream text(trace.frame(k, width, 0));
                for (string line; getline(text, line);) {
                    check_equal(ranges::count_if(line, is_character) <= width,
                                true,
                                fmt::format("step {}, width {}", k, width));
                }
            }
        }
    }
}

void self_check() {
    check_recording();
    check_tree();

    vector<int> small_coins = {1, 2, 5};
    vector<int> memo(7, -1);
    auto plain = record_calls([&] { min_coin_plain(6, small_coins); });
    auto memoized = record_calls([&] { min_coin(6, small_coins, memo); });
    check_equal(plain.total(), 64U, "plain calls");
    check_equal(memoized.total(), 19U, "memoized calls");
    check_equal(plain.different(), 11U, "different plain calls");
    check_equal(memoized.different(), 11U, "different memoized calls");

    vector<vector<int>> coin_sets = {
        {1, 2, 5},
        {3, 43},
        {2},
        {1, 3, 4},
        {4, 6, 8, 10},
        {7, 11}
    };
    for (auto& coins : coin_sets) {
        for (int sum = 0; sum <= 120; sum++) {
            vector<int> dp(sum + 1, -1);
            int expected = brute_force(sum, coins);
            auto name = fmt::format("{} with {}", sum, coins);
            check_equal(min_coin(sum, coins, dp), expected, name);
            check_equal(min_coin_tab(sum, coins), expected, name + " (tab)");
            if (sum <= 15) {
                check_equal(min_coin_plain(sum, coins), expected,
                            name + " (plain)");
            }
        }
    }
}

void demo() {
    // The same problem without and with memoization. q goes on.
    vector<int> small_coins = {1, 2, 5};
    vector<int> memo(7, -1);
    replay_calls([&] { min_coin_plain(6, small_coins); });
    replay_calls([&] { min_coin(6, small_coins, memo); });

    vector<int> coins = {3, 43};
    int sum = 100;

    vector<int> arr(sum + 1, -1);
    int ans = min_coin(sum, coins, arr);

    print(ans);

    print(min_coin_tab(sum, coins));
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
