// Tests of utils/dp_table.hpp: operators, origins of values, recorded steps,
// errors and the drawn table.

#include "utils/check.hpp"
#include "utils/dp_table.hpp"

#include <bits/stdc++.h>
using namespace std;

// ------------------------------ Algorithms -----------------------------------

// Fewest coins for every sum. The same code for a vector and a Table.
template <typename Dp>
void fill_coins(Dp& dp, int sum, const vector<int>& coins) {
    dp[0] = 0;
    for (int i = 1; i <= sum; i++) {
        for (int coin : coins) {
            if (i - coin < 0 || dp[i - coin] == INT_MAX) { continue; }
            dp[i] = min(dp[i], 1 + dp[i - coin]);
        }
    }
}

// Edit distance of all beginnings of two words
template <typename Dp>
void fill_distances(Dp& dp, const string& a, const string& b) {
    for (size_t i = 0; i <= a.size(); i++) {
        dp[i][0] = i;
    }
    for (size_t j = 0; j <= b.size(); j++) {
        dp[0][j] = j;
    }
    for (size_t i = 1; i <= a.size(); i++) {
        for (size_t j = 1; j <= b.size(); j++) {
            if (a[i - 1] == b[j - 1]) {
                dp[i][j] = dp[i - 1][j - 1];
            } else {
                dp[i][j] =
                    1 + min(dp[i - 1][j - 1], min(dp[i][j - 1], dp[i - 1][j]));
            }
        }
    }
}

auto coins_to_six() -> TableTrace {
    return record_table([] {
        Table<int> dp(7, INT_MAX);
        fill_coins(dp, 6, {1, 3, 4});
    });
}

auto all_steps(const TableTrace& trace) -> vector<string> {
    vector<string> texts;
    for (size_t k = 1; k <= trace.steps(); k++) {
        texts.push_back(trace.step_text(k));
    }
    return texts;
}

auto has(const string& text, const string& part) -> bool {
    return text.find(part) != string::npos;
}

// ------------------------------- Operators -----------------------------------

template <typename T, typename Operation>
void check_binary(Operation operation, const string& name) {
    for (T a : {T(7), T(-7), T(2), T(0)}) {
        for (T b : {T(3), T(-3), T(7), T(2)}) {
            Table<T> dp(2);
            dp[0] = a;
            dp[1] = b;
            auto expected = operation(a, b);
            auto text = fmt::format("{} {} {}", a, name, b);
            auto number = [](const auto& result) {
                if constexpr (requires { result.value; }) {
                    return result.value;
                } else {
                    return result;
                }
            };
            check_equal(number(operation(dp[0], dp[1])), expected,
                        text + ", cell and cell");
            check_equal(number(operation(dp[0], b)), expected,
                        text + ", cell and number");
            check_equal(number(operation(a, dp[1])), expected,
                        text + ", number and cell");
        }
    }
}

// change(x, y) does x += y or similar
template <typename T, typename Change>
void check_assignment(Change change, const string& name) {
    for (T a : {T(7), T(-7), T(0)}) {
        for (T b : {T(3), T(-3), T(2)}) {
            T expected = a;
            change(expected, b);
            auto text = fmt::format("{} {} {}", a, name, b);

            Table<T> dp(3);
            dp[0] = a;
            dp[1] = a;
            dp[2] = b;
            change(dp[0], dp[2]);
            change(dp[1], b);
            check_equal(dp[0].value, expected, text + ", with a cell");
            check_equal(dp[1].value, expected, text + ", with a number");
        }
    }
}

template <typename T>
void check_operators() {
    check_binary<T>([](const auto& a, const auto& b) { return a + b; }, "+");
    check_binary<T>([](const auto& a, const auto& b) { return a - b; }, "-");
    check_binary<T>([](const auto& a, const auto& b) { return a * b; }, "*");
    check_binary<T>([](const auto& a, const auto& b) { return a / b; }, "/");
    check_binary<T>([](const auto& a, const auto& b) { return a == b; }, "==");
    check_binary<T>([](const auto& a, const auto& b) { return a != b; }, "!=");
    check_binary<T>([](const auto& a, const auto& b) { return a < b; }, "<");
    check_binary<T>([](const auto& a, const auto& b) { return a <= b; }, "<=");
    check_binary<T>([](const auto& a, const auto& b) { return a > b; }, ">");
    check_binary<T>([](const auto& a, const auto& b) { return a >= b; }, ">=");

    check_assignment<T>([](auto& a, const auto& b) { a += b; }, "+=");
    check_assignment<T>([](auto& a, const auto& b) { a -= b; }, "-=");
    check_assignment<T>([](auto& a, const auto& b) { a *= b; }, "*=");
    check_assignment<T>([](auto& a, const auto& b) { a /= b; }, "/=");

    if constexpr (is_integral_v<T>) {
        check_binary<T>([](const auto& a, const auto& b) { return a % b; },
                        "%");
        check_assignment<T>([](auto& a, const auto& b) { a %= b; }, "%=");
    }
    Table<T> dp(1);
    dp[0] = T(5);
    check_equal((-dp[0]).value, T(-5), "unary minus");
}

// Records dp[2] = operation(dp[0], dp[1]) with the values 7 and 2
template <typename Operation>
auto step_of(Operation operation) -> string {
    auto trace = record_table([&] {
        Table<int> dp(3);
        dp[0] = 7;
        dp[1] = 2;
        dp[2] = operation(dp[0], dp[1]);
    });
    check_equal(trace.steps(), 3U, "one step per assignment");
    return trace.step_text(3);
}

// Records change(dp[0], dp[1]) with the values 7 and 2
template <typename Change>
auto change_of(Change change) -> string {
    auto trace = record_table([&] {
        Table<int> dp(2);
        dp[0] = 7;
        dp[1] = 2;
        change(dp[0], dp[1]);
    });
    check_equal(trace.steps(), 3U, "one step per compound assignment");
    return trace.step_text(3);
}

// The same formula with plain numbers and with a Table<T>
template <typename T, typename Formula>
void check_formula(vector<T> values, Formula formula, const string& name) {
    Table<T> dp(values.size());
    for (size_t i = 0; i < values.size(); i++) {
        dp[i] = values[i];
    }
    formula(values);
    formula(dp);
    for (size_t i = 0; i < values.size(); i++) {
        check_equal(dp[i].value, values[i], name);
    }
}

// Mixed types must be calculated in the type that plain C++ uses
void check_mixed_types() {
    const int mod = 1'000'000'007;
    const double tenth = 0.1;
    const int big = 1'000'000'000;
    const long long infinite = 1'000'000'000'000'000'000LL;
    check_formula<int>(
        {0, big, big}, [&](auto& dp) { dp[0] = (1LL * dp[1] * dp[2]) % mod; },
        "product modulo a prime");
    check_formula<int>(
        {0, big, big},
        [&](auto& dp) { dp[0] = (dp[1] + 1LL * dp[2] * 3) % mod; },
        "sum modulo a prime");
    check_formula<int>(
        {5, 0}, [&](auto& dp) { dp[1] = dp[0] < infinite; },
        "smaller than a long long");
    check_formula<int>(
        {-1, 0}, [&](auto& dp) { dp[1] = dp[0] == 4294967295LL; },
        "equal to a long long");
    check_formula<int>(
        {2'000'000'000}, [&](auto& dp) { dp[0] /= 3'000'000'000LL; },
        "/= long long");
    check_formula<int>(
        {7}, [&](auto& dp) { dp[0] %= 1LL << 32; }, "%= long long");
    check_formula<int>(
        {7, 0}, [&](auto& dp) { dp[1] = dp[0] * 1.5; }, "times a fraction");
    check_formula<int>({7}, [&](auto& dp) { dp[0] *= 0.5; }, "*= fraction");
    check_formula<int>(
        {3, 0}, [&](auto& dp) { dp[1] = dp[0] + string("ab").size(); },
        "plus a size");
    check_formula<short>(
        {30000, 30000, 0}, [&](auto& dp) { dp[2] = (dp[0] + dp[1]) / 2; },
        "short is calculated as int");
    check_formula<unsigned>(
        {3, 0}, [&](auto& dp) { dp[1] = (dp[0] - 5LL) < 0; },
        "unsigned minus a long long");
    check_formula<float>(
        {0.1F, 0}, [&](auto& dp) { dp[1] = dp[0] == tenth; },
        "float and double");
    check_formula<long long>(
        {infinite, 0}, [&](auto& dp) { dp[1] = (dp[0] + 1) % 7; },
        "long long and int");
    check_formula<double>(
        {7, 0}, [&](auto& dp) { dp[1] = dp[0] / 2; }, "double and int");

    auto trace = record_table([&] {
        Table<int> dp(3);
        dp[0] = big;
        dp[1] = big;
        dp[2] = (1LL * dp[0] * dp[1]) % mod;
    });
    check_equal(trace.step_text(3),
                string("write dp[2] = 49 from dp[0], dp[1]"),
                "origin through a long long");
}

void check_operator_origins() {
    using C = const table_cell<int>&;
    string both = " from dp[0], dp[1]";
    check_equal(step_of([](C a, C b) { return a + b; }),
                "write dp[2] = 9" + both, "origin of +");
    check_equal(step_of([](C a, C b) { return a - b; }),
                "write dp[2] = 5" + both, "origin of -");
    check_equal(step_of([](C a, C b) { return a * b; }),
                "write dp[2] = 14" + both, "origin of *");
    check_equal(step_of([](C a, C b) { return a / b; }),
                "write dp[2] = 3" + both, "origin of /");
    check_equal(step_of([](C a, C b) { return a % b; }),
                "write dp[2] = 1" + both, "origin of %");

    string first = " from dp[0]";
    check_equal(step_of([](C a, C) { return a + 1; }),
                "write dp[2] = 8" + first, "origin of cell + number");
    check_equal(step_of([](C a, C) { return 1 + a; }),
                "write dp[2] = 8" + first, "origin of number + cell");
    check_equal(step_of([](C a, C) { return 9 - a; }),
                "write dp[2] = 2" + first, "origin of number - cell");
    check_equal(step_of([](C a, C) { return a * 2; }),
                "write dp[2] = 14" + first, "origin of cell * number");
    check_equal(step_of([](C a, C) { return 70 / a; }),
                "write dp[2] = 10" + first, "origin of number / cell");
    check_equal(step_of([](C a, C) { return a % 4; }),
                "write dp[2] = 3" + first, "origin of cell % number");
    check_equal(step_of([](C a, C) { return -a; }), "write dp[2] = -7" + first,
                "origin of unary minus");

    using M = table_cell<int>&;
    check_equal(change_of([](M a, C b) { a += b; }), "write dp[0] = 9" + both,
                "origin of +=");
    check_equal(change_of([](M a, C b) { a -= b; }), "write dp[0] = 5" + both,
                "origin of -=");
    check_equal(change_of([](M a, C b) { a *= b; }), "write dp[0] = 14" + both,
                "origin of *=");
    check_equal(change_of([](M a, C b) { a /= b; }), "write dp[0] = 3" + both,
                "origin of /=");
    check_equal(change_of([](M a, C b) { a %= b; }), "write dp[0] = 1" + both,
                "origin of %=");
    check_equal(change_of([](M a, C) { a += 1; }), "write dp[0] = 8" + first,
                "origin of += number");

    // Comparisons are no steps, but their cells count as read
    auto check_comparison = [](auto compare, const string& name) {
        auto trace = record_table([&] {
            Table<int> dp(3);
            dp[0] = 7;
            dp[1] = 2;
            (void)compare(dp[0], dp[1]);
            dp[2] += 0;
        });
        check_equal(trace.steps(), 3U, name + " is no step");
        check_equal(trace.step_text(3), "keep dp[2] = 0, read dp[0], dp[1]",
                    name + " reads both cells");
    };
    check_comparison([](C a, C b) { return a == b; }, "==");
    check_comparison([](C a, C b) { return a != b; }, "!=");
    check_comparison([](C a, C b) { return a < b; }, "<");
    check_comparison([](C a, C b) { return a <= b; }, "<=");
    check_comparison([](C a, C b) { return a > b; }, ">");
    check_comparison([](C a, C b) { return a >= b; }, ">=");
}

// --------------------------------- Values ------------------------------------

void check_values() {
    static_assert(!is_convertible_v<table_cell<int>, int>);
    static_assert(!is_copy_constructible_v<Table<int>>);
    static_assert(!is_copy_constructible_v<Table2D<int>>);

    vector<vector<int>> coin_sets = {
        {1, 2, 5},
        {3, 43},
        {2},
        {7, 11}
    };
    for (const auto& coins : coin_sets) {
        for (int sum : {0, 1, 6, 50}) {
            vector<int> expected(sum + 1, INT_MAX);
            Table<int> dp(sum + 1, INT_MAX);
            fill_coins(expected, sum, coins);
            fill_coins(dp, sum, coins);
            for (int i = 0; i <= sum; i++) {
                check_equal(dp[i].value, expected[i],
                            fmt::format("sum {} with {}", i, coins));
            }
        }
    }

    mt19937 generator(42);
    auto random_word = [&] {
        string word(generator() % 8, ' ');
        ranges::generate(word, [&] { return "abc"[generator() % 3]; });
        return word;
    };
    for (int round = 0; round < 100; round++) {
        auto a = random_word();
        auto b = random_word();
        vector<vector<int>> expected(a.size() + 1, vector<int>(b.size() + 1));
        fill_distances(expected, a, b);
        vector<string> cells;
        auto trace = record_table([&] {
            Table2D<int> dp(a.size() + 1, b.size() + 1, -1);
            fill_distances(dp, a, b);
            check_equal(dp[a.size()][b.size()].value, expected.back().back(),
                        "distance of " + a + " and " + b);
        });
        for (const auto& row : expected) {
            for (int value : row) {
                cells.push_back(to_string(value));
            }
        }
        check_equal(trace.cells_at(trace.steps()), cells,
                    "table rebuilt from the steps");
    }

    auto is_outside = [](auto function) {
        try {
            function();
        } catch (const out_of_range&) { return true; }
        return false;
    };
    Table<int> dp(3);
    Table2D<int> grid(2, 3);
    check_equal(is_outside([&] { dp[2] = 1; }), false, "last cell");
    check_equal(is_outside([&] { dp[3] = 1; }), true, "after the last cell");
    check_equal(is_outside([&] { dp[-1] = 1; }), true, "negative index");
    check_equal(is_outside([&] { grid[1][2] = 1; }), false, "last 2D cell");
    check_equal(is_outside([&] { grid[2][0] = 1; }), true, "2D row");
    check_equal(is_outside([&] { grid[0][3] = 1; }), true, "2D column");

    auto other = std::move(dp);
    auto other_grid = std::move(grid);
    check_equal(other.size(), 3U, "moved table");
    check_equal(other_grid.rows(), 2U, "moved 2D table");
    check_equal(is_outside([&] { dp[0] = 1; }), true, "table after a move");
    check_equal(is_outside([&] { grid[0][0] = 1; }), true, "2D after a move");
}

// --------------------------------- Steps -------------------------------------

void check_steps() {
    check_equal(all_steps(coins_to_six()),
                vector<string>{
                    "write dp[0] = 0", "write dp[1] = 1 from dp[0]",
                    "write dp[2] = 2 from dp[1]", "write dp[3] = 3 from dp[2]",
                    "write dp[3] = 1 from dp[0]", "write dp[4] = 2 from dp[3]",
                    "keep dp[4] = 2, read dp[1]", "write dp[4] = 1 from dp[0]",
                    "write dp[5] = 2 from dp[4]", "keep dp[5] = 2, read dp[2]",
                    "keep dp[5] = 2, read dp[1]", "write dp[6] = 3 from dp[5]",
                    "write dp[6] = 2 from dp[3]", "keep dp[6] = 2, read dp[2]"},
                "steps for sum 6");

    // dp[0] is 5, dp[1] is 0 and dp[2] is 5
    auto last_step = [](auto assign) {
        auto trace = record_table([&] {
            Table<int> dp(4, 5);
            dp[0] = 5;
            dp[1] = 0;
            dp[2] = 5;
            assign(dp);
        });
        return trace.step_text(trace.steps());
    };
    using Dp = Table<int>&;
    check_equal(last_step([](Dp dp) { dp[0] = dp[0]; }),
                string("keep dp[0] = 5"), "itself");
    check_equal(last_step([](Dp dp) { dp[0] += 0; }), string("keep dp[0] = 5"),
                "plus 0");
    check_equal(last_step([](Dp dp) { dp[0] = min(dp[0], 9 + dp[1]); }),
                string("keep dp[0] = 5, read dp[1]"), "itself wins");
    check_equal(last_step([](Dp dp) { dp[0] = dp[0] + 1; }),
                string("write dp[0] = 6 from dp[0]"), "itself plus 1");
    check_equal(last_step([](Dp dp) { dp[0] += dp[1]; }),
                string("write dp[0] = 5 from dp[0], dp[1]"),
                "plus a cell of 0");
    check_equal(last_step([](Dp dp) { dp[0] = dp[2]; }),
                string("write dp[0] = 5 from dp[2]"), "equal cell");
    check_equal(last_step([](Dp dp) { dp[0] = 5; }), string("write dp[0] = 5"),
                "equal constant");
    check_equal(last_step([](Dp dp) { dp[0] = min(dp[0], dp[2]); }),
                string("keep dp[0] = 5, read dp[2]"), "equal, itself first");
    check_equal(last_step([](Dp dp) { dp[0] = min(dp[2], dp[0]); }),
                string("write dp[0] = 5 from dp[2]"), "equal, itself second");

    check_equal(
        last_step([](Dp dp) { dp[3] = 1 + min(dp[0], min(dp[1], dp[2])); }),
        string("write dp[3] = 1 from dp[1]"), "nested min");
    check_equal(last_step([](Dp dp) { dp[3] = max(dp[1], dp[2]); }),
                string("write dp[3] = 5 from dp[2]"), "max");
    check_equal(last_step([](Dp dp) {
                    auto best = dp[1];
                    best += dp[2];
                    best = max(best, dp[0] + 9);
                    dp[3] = best;
                }),
                string("write dp[3] = 14 from dp[0]"), "local variables");
    auto late_loser = record_table([] {
        Table<int> dp(4);
        dp[0] = 5;
        dp[1] = 2;
        auto best = dp[0];
        dp[2] = 7;
        dp[3] = min(dp[1], best);
    });
    check_equal(has(late_loser.frame(4, 80, 0), "\n dp <5>(2) 7 [2]\n"), true,
                "a local variable that loses is read");
    check_equal(last_step([](Dp dp) { dp[3] = dp[0] + dp[1] + dp[2] + dp[3]; }),
                string("write dp[3] = 15 from dp[0], dp[1], dp[2] and 1 more"),
                "many cells");
}

void check_errors() {
    // The type of the exception that record_table() ends with
    auto error_of = [](auto function) -> string {
        try {
            record_table(function);
        } catch (const length_error&) {
            return "length_error";
        } catch (const logic_error&) {
            return "logic_error";
        } catch (const runtime_error&) { return "runtime_error"; }
        return "none";
    };
    auto write = [](int n) {
        Table<int> dp(1);
        for (int i = 0; i < n; i++) {
            dp[0] = i;
        }
    };
    Table<int> outside(2);

    check_equal(error_of([&] { write(10'000); }), string("none"), "10,000");
    check_equal(error_of([&] { write(10'001); }), string("length_error"),
                "one more");
    check_equal(error_of([&] { outside[0] = 1; }), string("logic_error"),
                "write to a table from outside");
    check_equal(error_of([&] {
                    Table<int> dp(1);
                    dp[0] = outside[1];
                }),
                string("logic_error"), "read from a table from outside");

    table_cell<int> old_value;
    record_table([&] {
        Table<int> dp(1);
        old_value = dp[0] + 1;
    });
    check_equal(error_of([&] {
                    Table<int> dp(1);
                    dp[0] = old_value;
                }),
                string("logic_error"), "value from an earlier recording");

    // Slow if every read searches all earlier ones
    auto many_reads = record_table([] {
        Table<int> dp(100'000);
        int zeros = 0;
        for (int i = 1; i < 100'000; i++) {
            if (dp[i] == 0) { zeros++; }
        }
        dp[0] = zeros;
    });
    check_equal(many_reads.step_text(1), string("write dp[0] = 99999"),
                "many reads");

    auto catch_all = [](auto function) {
        return [=] {
            try {
                function();
            } catch (const exception&) {}
        };
    };
    check_equal(error_of(catch_all([&] { write(10'001); })),
                string("length_error"), "one more, caught by the algorithm");
    check_equal(error_of(catch_all([&] { outside[0] = 1; })),
                string("logic_error"), "from outside, caught by the algorithm");

    check_equal(error_of([] {
                    Table<int> dp(2);
                    dp[0] = 1;
                    throw runtime_error("fail");
                }),
                string("runtime_error"), "other exceptions pass through");
    check_equal(all_steps(record_table([] {
                    Table<int> dp(2);
                    dp[1] = 3;
                })),
                vector<string>{"write dp[1] = 3"}, "clean after an exception");
    outside[0] = 4;
    check_equal(outside[0].value, 4, "usable after the recording");
}

// --------------------------------- Frames ------------------------------------

// Characters, not bytes: skips the UTF-8 continuation bytes
auto count_characters(string_view line) -> int {
    return static_cast<int>(ranges::count_if(line, [](char byte) {
        return (static_cast<unsigned char>(byte) & 0xC0U) != 0x80U;
    }));
}

void check_frames() {
    auto coins = coins_to_six();
    check_equal(coins.frame(0, 80, 0), string("start\n"), "start");
    check_equal(coins.frame(2, 80, 0),
                string("step 2   write dp[1] = 1 from dp[0]          "
                       "[written] (from) <read>\n"
                       "     0  1  2  3  4  5  6\n"
                       " dp (0)[1] .  .  .  .  .\n"),
                "step 2");
    check_equal(coins.frame(13, 80, 0),
                string("step 13   write dp[6] = 2 from dp[3]          "
                       "[written] (from) <read>\n"
                       "     0  1  2  3  4  5  6\n"
                       " dp  0  1  2 (1) 1  2 [2]\n"),
                "step 13");
    check_equal(coins.frame(14, 80, 0),
                string("step 14   keep dp[6] = 2, read dp[2]          "
                       "[written] (from) <read>\n"
                       "     0  1  2  3  4  5  6\n"
                       " dp  0  1 <2> 1  1  2 [2]\n"),
                "step 14");
    check_equal(coins.frame(13, 13, 0),
                string("step 13   wri\n"
                       "     4  5  6\n"
                       " dp  1  2 [2]\n"),
                "only the columns that fit");

    auto grid = record_table([] {
        Table2D<int> dp(2, 3);
        dp[0][0] = 0;
        dp[0][1] = 1;
        dp[1][0] = INT_MAX;
        dp[1][1] = min(dp[0][0], min(dp[0][1], dp[1][0]));
    });
    check_equal(grid.frame(4, 80, 0),
                string("step 4   write dp[1][1] = 0 from dp[0][0]    "
                       "[written] (from) <read>\n"
                       "      0    1    2\n"
                       " 0 (  0)<  1>   .\n"
                       " 1 <inf>[  0]   .\n"),
                "2D frame");

    auto characters = record_table([] {
        Table<char> dp(2);
        dp[0] = 10;
    });
    check_equal(ranges::count(characters.frame(1, 80, 0), '\n'), 3,
                "characters are shown as numbers");

    auto two_tables = record_table([] {
        Table<int> a(2);
        Table<int> b(3);
        a[0] = 4;
        b[2] = a[0] + 1;
    });
    check_equal(two_tables.frame(2, 80, 0),
                string("step 2   write dp#2[2] = 5 from dp[0]        "
                       "[written] (from) <read>\n"
                       "       0  1  2\n"
                       " dp#2  .  . [5]\n"),
                "second table");

    auto five_rows = record_table([] {
        Table2D<int> dp(5, 2);
        for (int i = 0; i < 5; i++) {
            dp[i][1] = i;
        }
    });
    auto check_lines = [](const TableTrace& trace, size_t k,
                          const vector<pair<int, int>>& line_counts) {
        for (auto [height, lines] : line_counts) {
            auto text = trace.frame(k, 80, height);
            auto name = fmt::format("step {}, height {}", k, height);
            check_equal(ranges::count(text, '\n'), lines, name);
            check_equal(has(text, "\n    "), height == 0 || height >= 3,
                        name + ", index line");
            check_equal(has(text.substr(text.find('\n')), "["), height != 1,
                        name + ", written cell");
        }
    };
    check_lines(coins, 13,
                {
                    {0, 3},
                    {1, 1},
                    {2, 2},
                    {3, 3},
                    {4, 3}
    });
    for (size_t k = 1; k <= 5; k++) {
        check_lines(
            five_rows, k,
            {
                {0, 7},
                {1, 1},
                {2, 2},
                {3, 3},
                {4, 4},
                {7, 7},
                {8, 7}
        });
    }

    auto large_values = record_table([] {
        Table<int> dp(40);
        for (int i = 0; i < 40; i++) {
            dp[i] = i % 3 == 0 ? INT_MIN : i % 3 == 1 ? INT_MAX : -i;
        }
    });
    for (const auto& trace :
         {coins, grid, two_tables, five_rows, large_values}) {
        for (int width = 1; width <= 80; width++) {
            for (size_t k = 1; k <= trace.steps(); k++) {
                istringstream text(trace.frame(k, width, 0));
                string name = fmt::format("step {}, width {}", k, width);
                for (string line; getline(text, line);) {
                    check_equal(count_characters(line) <= width, true, name);
                }
                // The widest label and cell have 6 and 13 characters
                if (width >= 19) {
                    auto rows = trace.frame(k, width, 0);
                    rows = rows.substr(rows.find('\n'));
                    check_equal(has(rows, "[") && has(rows, "]"), true,
                                name + ", written cell");
                }
            }
        }
    }
}

void self_check() {
    check_operators<int>();
    check_operators<long long>();
    check_operators<double>();
    check_mixed_types();
    check_operator_origins();
    check_values();
    check_steps();
    check_errors();
    check_frames();
}

auto main() -> int { return run_tests(self_check); }
