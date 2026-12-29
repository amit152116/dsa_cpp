// Tests of utils/benchmark.hpp. They use a clock that the algorithms move
// forward themselves, so no result depends on the speed of the computer.

#include "utils/benchmark.hpp"
#include "utils/check.hpp"

#include <cmath>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>

using namespace std;

namespace {
using Numbers = vector<int>;

double g_now = 0;  // seconds on the fake clock

auto fake_clock() -> double { return g_now; }

void work(double microseconds) { g_now += microseconds * 1e-6; }

// Without OpenMP, there is always one thread
auto openmp_threads() -> int {
#ifdef _OPENMP
    return omp_get_max_threads();
#else
    return 1;
#endif
}

void set_openmp_threads([[maybe_unused]] int threads) {
#ifdef _OPENMP
    omp_set_num_threads(threads);
#endif
}

auto has(const string& text, const string& part) -> bool {
    return text.find(part) != string::npos;
}

// The type and the message of the error that the function throws
template <typename Function>
auto error_of(Function function) -> string {
    try {
        function();
    } catch (const invalid_argument& error) {
        return string("invalid: ") + error.what();
    } catch (const logic_error& error) {
        return string("logic: ") + error.what();
    } catch (const exception& error) {
        return string("other: ") + error.what();
    }
    return "none";
}

// A race whose algorithms only take the given time
class FakeRace {
  public:

    explicit FakeRace(RaceOptions options = {}) : race(options, fake_clock) {}

    template <typename Cost>
    void add(const string& name, Cost cost) {
        race.add(name, [cost](const Numbers& nums) {
            work(cost(static_cast<double>(nums.size())));
            return 0;
        });
    }

    Race<Numbers, int> race;
};

auto zeros(int n, mt19937& /*generator*/) -> Numbers { return Numbers(n); }

// ---------------------------------------------------------------- Growth
void check_growth() {
    FakeRace fake;
    fake.add("linear", [](double n) { return n; });
    fake.add("square", [](double n) { return n * n / 100; });
    fake.add("n log n", [](double n) { return n * log2(n) / 10; });
    auto growth = fake.race.over_sizes({32, 64, 128, 256}, zeros);
    growth.warnings.clear();
    check_equal(
        growth.text(),
        string("     n            linear            square           n log n\n"
               "    32    32.0 us           10.2 us           16.0 us\n"
               "    64    64.0 us   x2.0    41.0 us   x4.0    38.4 us   x2.4\n"
               "   128   128.0 us   x2.0   163.8 us   x4.0    89.6 us   x2.3\n"
               "   256   256.0 us   x2.0   655.4 us   x4.0   204.8 us   x2.3\n"
               "grows             n^1.00            n^2.00            n^1.23\n"
               "\n"
               "When n doubles: x2 is n, a bit more than x2 is n log n, "
               "x4 is n^2.\n"),
        "growth table");
    check_equal(fmt::format("{}", growth), growth.text(), "can be printed");

    FakeRace close;
    close.add("fib", [](double n) { return pow(1.6, n); });
    const auto text = close.race.over_sizes({10, 11, 12, 13}, zeros).text();
    check_equal(has(text, "x1.60 per n"), true, "factor per step");
    check_equal(has(text, "When n doubles"), false, "no hint without doubling");

    FakeRace two;
    two.add("linear", [](double n) { return n; });
    check_equal(has(two.race.over_sizes({10, 20}, zeros).text(), "grows"),
                false, "two sizes are not enough for the slope");
    check_equal(has(two.race.over_sizes({10, 30, 90}, zeros).text(), "doubles"),
                false, "no hint for other steps");

    FakeRace names;
    names.add("a name that is longer than a column",
              [](double n) { return n; });
    names.add("b", [](double n) { return n; });
    auto wide = names.race.over_sizes({10, 20}, zeros);
    wide.warnings.clear();
    const string wide_text = wide.text();
    check_equal(wide_text.substr(0, wide_text.find('\n')),
                string("     n  a name that is longer than a column") +
                    string(17, ' ') + "b",
                "long names");
}

void check_wide_numbers() {
    FakeRace fake;
    fake.add("a", [](double n) { return n < 100 ? 0.1 : 200; });
    auto growth = fake.race.over_sizes({10, 1'000'000}, zeros);
    growth.warnings.clear();
    check_equal(growth.text(),
                string("       n                 a\n"
                       "      10     100 ns\n"
                       " 1000000   200.0 us  x2000\n"),
                "large sizes and factors");
}

void check_too_slow_sizes() {
    FakeRace fake({.max_run = 0.001});
    int slow_runs = 0;
    fake.add("fast", [](double n) { return n; });
    fake.add("slow", [&](double n) {
        slow_runs++;
        return n * n;
    });
    // 100 us, 400 us, 1.6 ms
    auto growth = fake.race.over_sizes({10, 20, 40, 80}, zeros);
    check_equal(growth.seconds[1][1].has_value(), true, "20 is measured");
    check_equal(growth.seconds[2][1].has_value(), false, "40 is too slow");
    check_equal(growth.seconds[3][1].has_value(), false, "80 is skipped");
    check_equal(growth.seconds[3][0].has_value(), true, "the others go on");
    growth.warnings.clear();
    check_equal(has(growth.text(), "    40    40.0 us   x2.0          -\n"),
                true, "a dash in the table");
    slow_runs = 0;
    (void)fake.race.over_sizes({40, 80}, zeros);
    check_equal(slow_runs, 1, "one run is enough to see it");
}

// ---------------------------------------------------------------- Ranking
void check_ranking() {
    FakeRace fake;
    fake.add("slow", [](double) { return 250; });
    fake.add("twin a", [](double) { return 40; });
    fake.add("best", [](double) { return 20; });
    fake.add("twin b", [](double) { return 40; });
    auto ranking =
        fake.race.over_inputs(5, {
                                     {"zeros", zeros},
                                     {"again", zeros}
    });
    ranking.warnings.clear();
    const string table =
        "  1. best           20.0 us\n"
        "  2. twin a         40.0 us   x2.00   (2.00 to 2.00)\n"
        "  2. twin b         40.0 us   x2.00   (2.00 to 2.00)   no clear "
        "difference to twin a\n"
        "  4. slow          250.0 us   x12.5   (12.5 to 12.5)\n";
    check_equal(ranking.text(),
                "zeros, n = 5\n" + table + "\nagain, n = 5\n" + table,
                "ranking table");
    check_equal(fmt::format("{}", ranking), ranking.text(), "can be printed");

    // c differs from a, the first of the place, but not from b
    vector<vector<double>> rounds(3);
    for (int i = 0; i < 20; i++) {
        rounds[0].push_back(100);
        rounds[1].push_back(i % 2 == 0 ? 99 : 102);
        rounds[2].push_back(101);
    }
    const auto entries = benchmark_detail::rank({"a", "b", "c"}, rounds, 42);
    check_equal(vector{entries[0].place, entries[1].place, entries[2].place},
                vector{1, 1, 3}, "compared with the first of the place");
    check_equal(entries[1].same_as, string("a"), "shared place");

    // b has the larger median, but is faster in most rounds
    const auto odd = benchmark_detail::rank(
        {
            "a", "b"
    },
        {{10, 10, 10, 20, 30, 30, 30}, {9, 9, 9, 21, 27, 27, 27}}, 42);
    check_equal(odd[1].name + " " + to_string(odd[1].place), string("b 1"),
                "not a worse place");
    benchmark_detail::Ranking contradiction{1, 0.1, {{"odd", odd}}, {}};
    check_equal(has(contradiction.text(), "   faster than a in most rounds\n"),
                true, "says why");
}

void check_too_slow_inputs() {
    Race<Numbers, int> race({.max_run = 0.001}, fake_clock);
    race.add("fast", [](const Numbers&) { return work(30), 0; });
    race.add("picky", [](const Numbers& nums) {
        return work(nums[0] == 1 ? 5000 : 10), 0;
    });
    auto ones = [](int n, mt19937&) { return Numbers(n, 1); };
    auto ranking = race.over_inputs(3, {
                                           {"ones",  ones },
                                           {"zeros", zeros}
    });
    ranking.warnings.clear();
    check_equal(
        ranking.text(),
        string("ones, n = 3\n"
               "  1. fast           30.0 us\n"
               "  -  picky       not measured, one run takes longer than "
               "0.001 s\n"
               "\n"
               "zeros, n = 3\n"
               "  1. picky          10.0 us\n"
               "  2. fast           30.0 us   x3.00   (3.00 to 3.00)\n"),
        "takes part again for the next kind");
}

// ------------------------------------------------------------- Statistics
void check_statistics() {
    using namespace benchmark_detail;
    check_equal(median({3, 1, 2}), 2.0, "median, odd");
    check_equal(median({4, 1, 2, 3}), 2.5, "median, even");
    const Factor factor = factor_of({2, 9, 8}, {1, 3, 2}, 42);
    check_equal(factor.median, 3.0, "median of the factors");
    vector<double> spread(100);
    iota(spread.begin(), spread.end(), 1);
    const Factor middle = factor_of(spread, vector<double>(100, 1), 42);
    check_equal(middle.low > 30 && middle.low < 48, true, "low end");
    check_equal(middle.high > 53 && middle.high < 71, true, "high end");
    check_equal(slope({1, 2, 3}, {5, 7, 9}), 2.0, "slope");
    check_equal(time_text(3.91e-7), string("391 ns"), "ns");
    check_equal(time_text(2.5e-9), string("2.5 ns"), "a few ns");
    check_equal(time_text(9.54e-6), string("9.5 us"), "us");
    check_equal(time_text(0.0123), string("12.3 ms"), "ms");
    check_equal(time_text(2.345), string("2.35 s"), "s");

    // The range must contain the true factor 1.5 in about 95 of 100 races
    mt19937 generator(7);
    uniform_real_distribution<double> noise(0.8, 1.2);
    int hits = 0;
    int equal = 0;
    for (int i = 0; i < 100; i++) {
        // About 20 rounds
        FakeRace fake({.target_seconds = 0.0024});
        fake.add("a", [&](double) { return 100 * noise(generator); });
        fake.add("b", [&](double) { return 150 * noise(generator); });
        fake.add("a again", [&](double) { return 100 * noise(generator); });
        const auto ranking = fake.race.over_inputs(1, {
                                                          {"zeros", zeros}
        });
        const auto& entries = ranking.kinds[0].entries;
        // Relative to whichever of the two equal ones is in front
        hits += entries[2].factor.low <= 1.5 && entries[2].factor.high >= 1.5;
        equal += entries[1].place == 1;
    }
    check_equal(hits >= 90, true, "range contains the factor");
    check_equal(equal >= 90, true, "equal algorithms share a place");
}

// ----------------------------------------------------------------- Rounds
// Which inputs each algorithm got, and in which order the algorithms ran
struct Log {
    map<string, vector<unsigned>> inputs;
    vector<string> runs;  // the names in the order of the runs
};

struct Item {
    unsigned id = 0;
    bool is_changed = false;
    auto operator==(const Item& other) const -> bool = default;
};

auto items(int /*n*/, mt19937& generator) -> Item {
    return {static_cast<unsigned>(generator()), false};
}

struct LogCost {
    string name;
    double microseconds;
};

auto log_race(const vector<LogCost>& costs, RaceOptions options = {}) -> Log {
    Log log;
    bool is_fresh = true;
    Race<Item> race(options, fake_clock);
    for (const auto& [name, microseconds] : costs) {
        race.add(name, [&log, &is_fresh, name, microseconds](Item& item) {
            is_fresh = is_fresh && !item.is_changed;
            item.is_changed = true;
            log.inputs[name].push_back(item.id);
            log.runs.push_back(name);
            work(microseconds);
        });
    }
    (void)race.over_sizes({1}, items);
    check_equal(is_fresh, true, "every run gets a fresh copy");
    return log;
}

// Without the five runs of the warm-up
auto measured(const vector<unsigned>& inputs) -> vector<unsigned> {
    return {inputs.begin() + 5, inputs.end()};
}

void check_rounds() {
    // 20 us need 10 inputs of 2 us. The target ends it: 0.1 s for each of two
    // algorithms, 20 + 30 us per round, would be 4000 rounds, so 200 it is
    auto log = log_race({
        {"a", 2},
        {"b", 3}
    });
    auto a = measured(log.inputs["a"]);
    auto b = measured(log.inputs["b"]);
    check_equal(a.size(), size_t{2000}, "200 rounds of 10 inputs");
    check_equal(a, b, "equal inputs for all");
    check_equal(set(a.begin(), a.end()).size(), a.size(), "always new inputs");

    // One input per round: the second round of a pair has the reverse order
    log = log_race({
        {"a", 20},
        {"b", 30},
        {"c", 40}
    });
    set<vector<string>> orders;
    bool are_reversed = true;
    for (auto it = log.runs.begin() + 15; it != log.runs.end(); it += 6) {
        orders.insert({it, it + 3});
        are_reversed =
            are_reversed && equal(it, it + 3, make_reverse_iterator(it + 6));
    }
    check_equal(are_reversed, true, "reverse order in every second round");
    check_equal(orders.size(), size_t{6}, "every order comes up");

    // 1 ms and 1 ms: 0.2 s are 100 rounds of one input
    log = log_race({
        {"a", 1000},
        {"b", 1000}
    });
    check_equal(measured(log.inputs["a"]).size(), size_t{100}, "target");
    // 50 ms are more than the target allows, but 10 rounds are the minimum
    log = log_race({
        {"a", 50000}
    });
    check_equal(measured(log.inputs["a"]).size(), size_t{10}, "at least 10");
    log = log_race(
        {
            {"a", 1000}
    },
        {.target_seconds = 0.05});
    check_equal(measured(log.inputs["a"]).size(), size_t{50}, "smaller target");

    // The slow one may take 10 ms per round, so 2 runs of 4 ms. The fast one
    // needs 20 runs of 1 us, all with different inputs
    log = log_race({
        {"slow", 4000},
        {"fast", 1   }
    });
    auto slow = measured(log.inputs["slow"]);
    auto fast = measured(log.inputs["fast"]);
    check_equal(fast.size(), slow.size() * 10, "20 runs next to 2");
    check_equal(set(fast.begin(), fast.end()).size(), fast.size(),
                "a slow one does not make a fast one repeat inputs");
    bool are_first = true;
    for (size_t i = 0; i < slow.size(); i++) {
        are_first = are_first && slow[i] == fast[i / 2 * 20 + i % 2];
    }
    check_equal(are_first, true,
                "the slow one gets the first part of the list");

    // A small target must not shorten the list either
    log = log_race(
        {
            {"a", 1}
    },
        {.target_seconds = 1e-4});
    a = measured(log.inputs["a"]);
    check_equal(a.size() >= 200, true, "20 inputs per round");
    check_equal(set(a.begin(), a.end()).size(), a.size(), "small target");

    // Free: the longest list. The sixth run is the first one after the warm-up,
    // and the whole list exists by then
    Race<int, int> longest({}, fake_clock);
    int made = 0;
    int runs = 0;
    longest.add("free", [&](int) {
        if (++runs == 6) { throw runtime_error("enough"); }
        return 0;
    });
    check_equal(error_of([&] {
                    return longest.over_sizes(
                        {1}, [&](int, mt19937&) { return ++made; });
                }),
                string("other: enough"), "stopped");
    check_equal(made, 5 + 10'000, "at most 10,000 inputs");
}

// Whoever runs second in a round is much faster, as if both share some code
void check_position() {
    int runs = 0;
    Race<int, int> race({}, fake_clock);
    for (const char* name : {"a", "b"}) {
        race.add(name,
                 [&runs](int) { return work(runs++ % 2 == 0 ? 90 : 40), 0; });
    }
    auto one = [](int, mt19937&) { return 1; };
    const auto ranking = race.over_inputs(1, {
                                                 {"one", one}
    });
    const auto& second = ranking.kinds[0].entries[1];
    check_equal(benchmark_detail::time_text(second.seconds), string("60.0 us"),
                "both positions count");
    check_equal(benchmark_detail::factor_text(second.factor.low) + " " +
                    benchmark_detail::factor_text(second.factor.high),
                string("1.00 1.00"), "no advantage from the position");
    check_equal(has(ranking.text(), "times differ"), false,
                "the position is no reason for a warning");
}

void check_warm_up() {
    // Runs 1 to 5 are the warm-up. The first is slow and does not count, and
    // the fastest of the others says that 2 runs of 10 us are needed
    int runs = 0;
    int made = 0;
    Race<int, int> estimate({.target_seconds = 0.001}, fake_clock);
    estimate.add("a", [&](int) {
        runs++;
        if (runs == 6) { throw runtime_error("enough"); }
        work(runs == 1 ? 1 : runs == 3 ? 10 : 500);
        return 0;
    });
    auto counting = [&](int, mt19937&) { return ++made; };
    check_equal(error_of([&] { return estimate.over_sizes({1}, counting); }),
                string("other: enough"), "stopped after the warm-up");
    check_equal(made, 5 + 2, "fastest of the last four runs");

    // Too slow and wrong only with the fifth input
    made = 0;
    Race<int, int> late({.max_run = 0.001}, fake_clock);
    late.add("a", [&](int id) { return work(id == 5 ? 2000 : 10), 0; });
    check_equal(late.over_sizes({1}, counting).seconds[0][0].has_value(), false,
                "every run of the warm-up can be too slow");
    made = 0;
    Race<int, int> wrong({}, fake_clock);
    wrong.add("a", [](int) { return work(10), 0; });
    wrong.add("b", [](int id) { return work(10), id == 5 ? 1 : 0; });
    check_equal(error_of([&] { return wrong.over_sizes({1}, counting); }),
                string("logic: Race: a and b give different results for n = 1"),
                "every result of the warm-up is compared");

    // The warm-up has inputs of its own, and other sizes have other inputs
    set<unsigned> ids;
    int count = 0;
    Race<Item> race({}, fake_clock);
    race.add("a", [&](Item& item) {
        ids.insert(item.id);
        count++;
        work(1000);
    });
    (void)race.over_sizes({1, 2}, items);
    check_equal(ids.size(), static_cast<size_t>(count), "all inputs differ");
}

void check_expensive_inputs() {
    // An input takes 5 ms, a search in it 1 us. A list of 20 would be 100 ms
    // and a lot of memory, so the list has 2
    Race<Numbers, int> race({}, fake_clock);
    int made = 0;
    int runs = 0;
    race.add("search", [&](const Numbers&) { return runs++, work(1), 0; });
    (void)race.over_sizes({4}, [&](int n, mt19937&) {
        made++;
        work(5000);
        return Numbers(n);
    });
    check_equal(made, 5 + 20, "10 rounds of 2 inputs");
    check_equal(runs, 5 + 200, "each round still takes 20 us");

    // Building takes 5 ms too, so there is no room for repeats
    made = 0;
    runs = 0;
    Race<int, int> builds({}, fake_clock);
    builds.add(
        "builds", [&](int) { return made++, work(5000), 0; },
        [&](int&, int) { return runs++, work(1), 0; });
    (void)builds.over_sizes({4}, [](int n, mt19937&) { return n; });
    check_equal(made, 5 + 20, "10 rounds of 2 builds");
    check_equal(runs, made, "one run per build");
}

void check_what_is_timed() {
    // Copies, builds and comparisons move the clock too, but do not count
    struct Slow {
        Slow() = default;

        Slow(const Slow&) { work(300); }

        Slow(Slow&&) noexcept = default;
        auto operator=(const Slow&) -> Slow& = default;
        auto operator=(Slow&&) noexcept -> Slow& = default;

        ~Slow() { work(200); }

        auto operator==(const Slow&) const -> bool { return work(100), true; }
    };

    Race<Slow> changes({}, fake_clock);
    changes.add("changes", [](Slow&) { work(40); });
    auto maker = [](int, mt19937&) { return work(500), Slow(); };
    auto time_of = [](const auto& growth) {
        return benchmark_detail::time_text(*growth.seconds[0][0]);
    };
    check_equal(time_of(changes.over_sizes({1}, maker)), string("40.0 us"),
                "form 1: only the algorithm");

    Race<int, Slow> results({}, fake_clock);
    results.add("results", [](int) { return work(60), Slow(); });
    auto number = [](int n, mt19937&) { return n; };
    check_equal(time_of(results.over_sizes({1}, number)), string("60.0 us"),
                "form 2: not the end of the results");

    Race<Slow, int> builds({}, fake_clock);
    builds.add(
        "builds", [](const Slow&) { return work(700), 1; },
        [](int& built, const Slow&) { return work(50), built; });
    check_equal(time_of(builds.over_sizes({1}, maker)), string("50.0 us"),
                "form 3: only the function");
}

// ------------------------------------------------------------------- Seed
void check_seed() {
    auto inputs_of = [](RaceOptions options, double factor = 1) {
        auto log = log_race(
            {
                {"a", 1000 * factor}
        },
            options);
        return measured(log.inputs["a"]);
    };
    const auto usual = inputs_of({});
    check_equal(inputs_of({}), usual, "same inputs every time");
    check_equal(inputs_of({.seed = 42}), usual, "42 is the default");
    check_equal(inputs_of({.seed = 43}) == usual, false, "another seed");

    const auto slower = inputs_of({}, 10);
    check_equal(slower.size() < usual.size(), true, "fewer rounds");
    check_equal(slower, vector(usual.begin(), usual.begin() + ssize(slower)),
                "a slower computer gets the same inputs");

    // A longer list does not change the inputs of the shorter one
    auto first_of_round = [](const Log& log, size_t list, size_t round) {
        return log.inputs.at("a")[5 + round * list];
    };
    const auto ones = log_race({
        {"a", 20}
    });
    const auto tens = log_race({
        {"a", 2}
    });
    check_equal(first_of_round(ones, 1, 3), first_of_round(tens, 10, 3),
                "inputs do not depend on the length of the list");
}

// ------------------------------------------------------------ Three forms
struct Tree {
    explicit Tree(const Numbers& nums) : keys(nums.begin(), nums.end()) {}

    Tree(const Tree&) = delete;
    Tree(Tree&&) = delete;
    auto operator=(const Tree&) -> Tree& = delete;
    auto operator=(Tree&&) -> Tree& = delete;
    ~Tree() = default;
    set<int> keys;
};

struct Path {  // no ==
    int length = 0;
    int first = 0;
};

void check_forms() {
    // Real functions, so the real clock
    const RaceOptions quick = {.target_seconds = 0.001};

    Race<Numbers> sorts(quick);
    sorts.add("std::sort", [](auto& nums) { sort(nums.begin(), nums.end()); });
    sorts.add("stable", [](auto& nums) {
        stable_sort(nums.begin(), nums.end());
        return 5;  // a result that nobody asked for
    });
    check_equal(
        error_of([&] { return sorts.over_sizes({1, 9}, random_numbers); }),
        string("none"), "form 1, equal");
    sorts.add("broken", [](auto& nums) { nums.back()++; });
    check_equal(
        error_of([&] { return sorts.over_sizes({9}, sorted_numbers); }),
        string("logic: Race: std::sort and broken give different results "
               "for n = 9"),
        "form 1, different");

    Race<int, bool> even(quick);
    even.add("modulo", [](int n) { return n % 2 == 0; });
    even.add("bit", [](const int& n) { return (n & 1) == 0; });
    auto number = [](int n, mt19937&) { return n; };
    check_equal(error_of([&] { return even.over_sizes({4, 5}, number); }),
                string("none"), "form 2, equal");
    even.add("always", [](int) { return true; });
    check_equal(error_of([&] { return even.over_sizes({4, 5}, number); }),
                string("logic: Race: modulo and always give different results "
                       "for n = 5"),
                "form 2, different");
    check_equal(
        error_of([&] { return even.crossover("bit", "always", 1, 9, number); }),
        string("logic: Race: bit and always give different results for "
               "n = 1"),
        "crossover compares too");

    Race<Numbers, int> lookups(quick);
    lookups.add(
        "tree", [](const Numbers& nums) { return make_unique<Tree>(nums); },
        [](auto& tree, const auto& nums) {
            int count = 0;
            for (int num : nums) {
                count += static_cast<int>(tree->keys.count(num));
            }
            return count;
        });
    lookups.add("count", [](const auto& nums) { return ssize(nums); });
    check_equal(
        error_of([&] { return lookups.over_sizes({3, 30}, random_numbers); }),
        string("none"), "form 3 gets the tree and the input");

    Race<int, Path> paths(quick);
    paths.add("up", [](int n) { return Path{n, 1}; });
    paths.add("down", [](int n) { return Path{n, 2}; });
    check_equal(
        has(error_of([&] { return paths.over_sizes({4}, number); }),
            "logic: Race: the results have no ==, so say with same_if()"),
        true, "a type without ==");
    paths.same_if(
        [](const auto& a, const auto& b) { return a.length == b.length; });
    check_equal(error_of([&] { return paths.over_sizes({4}, number); }),
                string("none"), "same_if");

    Race<int, tuple<Path, int>> tuples(quick);
    tuples.add("a", [](int n) { return tuple(Path{n, 1}, n); });
    tuples.same_if([](auto& a, auto& b) { return get<1>(a) == get<1>(b); });
    check_equal(error_of([&] { return tuples.over_sizes({4}, number); }),
                string("none"), "a tuple with a type without ==");

    Race<int, vector<Path>> lists(quick);
    lists.add("a", [](int n) { return vector<Path>(n); });
    lists.same_if([](auto& a, auto& b) { return a.size() == b.size(); });
    check_equal(error_of([&] { return lists.over_sizes({4}, number); }),
                string("none"), "a vector of a type without ==");
}

// -------------------------------------------------------------- Crossover
void check_crossover_rules() {
    using benchmark_detail::crossover_sizes;
    using benchmark_detail::find_crossover;
    check_equal(crossover_sizes(8, 256),
                Numbers{8,  10, 11, 13, 16,  19,  23,  27,  32,  38, 45,
                        54, 64, 76, 91, 108, 128, 152, 181, 215, 256},
                "four sizes per doubling");
    check_equal(crossover_sizes(1, 4), Numbers{1, 2, 3, 4}, "no size twice");
    check_equal(crossover_sizes(8, 2048).size(), size_t{33}, "8 to 2048");
    check_equal(crossover_sizes(INT_MAX - 5, INT_MAX),
                Numbers{INT_MAX - 5, INT_MAX}, "largest sizes");

    // One letter per size 1, 2, 3, ...: a or b wins, or a dot
    auto text_of = [](const string& winners) {
        Numbers sizes;
        for (size_t i = 0; i < winners.size(); i++) {
            sizes.push_back(static_cast<int>(i) + 1);
        }
        return find_crossover("a", "b", sizes, winners).text();
    };
    check_equal(
        text_of("aaabbb"),
        string("b is faster from n = 4 on, a up to n = 3 (tested 1 to 6)\n"),
        "crossover");
    check_equal(
        text_of("bbbaaa"),
        string("a is faster from n = 4 on, b up to n = 3 (tested 1 to 6)\n"),
        "the other way round");
    check_equal(
        text_of("aa..bbb"),
        string("b is faster from n = 5 on, a up to n = 2 (tested 1 to 7)\n"),
        "unclear in the middle");
    check_equal(text_of("..bbb"),
                string("b is faster from n = 3 on, below that it is unclear "
                       "(tested 1 to 5)\n"),
                "the other one never wins");
    check_equal(text_of("bbbb"),
                string("b is faster at all sizes (tested 1 to 4)\n"), "always");
    check_equal(text_of("abbabbb"),
                string("b is faster from n = 5 on, a up to n = 4, the winner "
                       "changes more than once below that (tested 1 to 7)\n"),
                "lost size in the middle");
    check_equal(text_of("bb.bbb"),
                string("b is faster from n = 4 on, below that it is unclear "
                       "(tested 1 to 6)\n"),
                "unclear size moves the start");
    const string unclear =
        "no clear winner at the largest sizes (tested 1 to 6)\n";
    check_equal(text_of("aaaaab"), unclear, "only the last size");
    check_equal(text_of("aaaabb"), unclear, "only the last two sizes");
    check_equal(text_of("aaabb."), unclear, "unclear at the end");
    check_equal(
        text_of("bb"),
        string("no clear winner at the largest sizes (tested 1 to 2)\n"),
        "too few sizes were fast enough");
    check_equal(text_of(""), string("both are too slow at every size\n"),
                "nothing tested");
}

void check_crossover_race() {
    FakeRace fake;
    fake.add("square", [](double n) { return n * n; });
    fake.add("linear", [](double n) { return 30 * n; });
    auto text_of = [&](const auto& race, const char* a, const char* b,
                       int high) {
        auto result = race.crossover(a, b, 8, high, zeros);
        result.warnings.clear();
        return result.text();
    };
    const string expected =
        "linear is faster from n = 32 on, square up to n = 27 (tested 8 to "
        "100)\n";
    check_equal(text_of(fake.race, "square", "linear", 100), expected, "race");
    check_equal(text_of(fake.race, "linear", "square", 100), expected,
                "swapped");

    // From 38 on, square takes more than 1.1 ms. From 128 on, linear does too
    FakeRace slow({.max_run = 0.0011});
    slow.add("square", [](double n) { return n * n; });
    slow.add("linear", [](double n) { return 10 * n; });
    check_equal(text_of(slow.race, "square", "linear", 200),
                string("linear is faster from n = 11 on, square up to n = 8 "
                       "(tested 8 to 108)\n"),
                "too slow: one loses, both end the test");
    // The one that is too slow loses, also if it was never compared
    FakeRace never({.max_run = 0.001});
    never.add("slow", [](double) { return 2000; });
    never.add("fast", [](double) { return 10; });
    check_equal(text_of(never.race, "slow", "fast", 20),
                string("fast is faster at all sizes (tested 8 to 20)\n"),
                "too slow from the start");
}

// --------------------------------------------------------------- Computer
void check_threads() {
    using tbb::global_control;
    constexpr auto kTbb = global_control::max_allowed_parallelism;
    const int openmp_before = openmp_threads();
    set_openmp_threads(3);
    const int three = openmp_threads();
    const auto tbb_before = global_control::active_value(kTbb);

    int openmp = 0;
    size_t tbb = 0;
    auto run = [&](RaceOptions options, bool throws = false,
                   const string& kind = "sizes") {
        options.target_seconds = 0.001;
        Race<int, int> race(options, fake_clock);
        race.add("threads", [&](int) {
            work(100);
            openmp = openmp_threads();
            tbb = global_control::active_value(kTbb);
            if (throws) { throw runtime_error("stop"); }
            return 0;
        });
        race.add("other", [](int) { return work(100), 0; });
        auto number = [](int n, mt19937&) { return n; };
        if (kind == "sizes") { (void)race.over_sizes({1}, number); }
        if (kind == "inputs") {
            (void)race.over_inputs(1, {
                                          {"n", number}
            });
        }
        if (kind == "crossover") {
            (void)race.crossover("threads", "other", 1, 4, number);
        }
    };

    run({});
    check_equal(openmp, 1, "OpenMP gets one thread");
    check_equal(tbb, size_t{1}, "TBB gets one thread");
    check_equal(openmp_threads(), three, "OpenMP is set back");
    check_equal(global_control::active_value(kTbb), tbb_before,
                "TBB is set back");

    for (const char* kind : {"inputs", "crossover"}) {
        openmp = 0;
        tbb = 0;
        run({}, false, kind);
        check_equal(openmp, 1, kind);
        check_equal(tbb, size_t{1}, kind);
        check_equal(openmp_threads(), three, kind);
    }

    run({.threads = 2});
    check_equal(tbb, size_t{2}, "TBB gets two threads");
    check_equal(openmp, min(2, three), "OpenMP gets two threads");
    run({.threads = 0});
    check_equal(openmp, three, "OpenMP is left alone");
    check_equal(tbb, tbb_before, "TBB is left alone");

    check_equal(error_of([&] { run({}, true); }), string("other: stop"),
                "the exception passes through");
    check_equal(openmp_threads(), three,
                "OpenMP is set back after an exception");
    check_equal(global_control::active_value(kTbb), tbb_before,
                "TBB is set back after an exception");
    set_openmp_threads(openmp_before);
}

void check_warnings() {
    FakeRace steady;
    steady.add("steady", [](double) { return 100; });
    const string calm = steady.race.over_sizes({1}, zeros).text();
    check_equal(has(calm, "not optimized, use ./r -f"),
                !benchmark_detail::kIsOptimized, "Debug build");
    check_equal(has(calm, "times differ"), false, "steady times");
    vector<double> close;
    vector<double> apart;
    for (int i = 0; i < 40; i++) {
        close.push_back(i % 2 == 0 ? 100 : 118);
        apart.push_back(i % 2 == 0 ? 100 : 125);
    }
    check_equal(benchmark_detail::is_shaky(close), false, "17% is fine");
    check_equal(benchmark_detail::is_shaky(apart), true, "22% is not");
    check_equal(RaceOptions{}.max_run, 0.1, "default of max_run");

    int run = 0;
    FakeRace shaky;
    shaky.add("steady", [](double) { return 100; });
    shaky.add("shaky", [&](double) { return ++run / 4 % 2 == 0 ? 100 : 150; });
    const string warning =
        "shaky: times differ by more than 20% between rounds: other programs, "
        "or "
        "inputs that are not equally hard\n";
    check_equal(has(shaky.race.over_sizes({1, 2}, zeros).text(), warning), true,
                "growth warns");
    check_equal(has(shaky.race
                        .over_inputs(1,
                                     {
                                         {"zeros", zeros}
    })
                        .text(),
                    warning),
                true, "ranking warns");
    check_equal(has(shaky.race.crossover("shaky", "steady", 1, 9, zeros).text(),
                    warning),
                true, "crossover warns");

    // Inputs that take long to make, and runs of 1 us
    FakeRace brief;
    brief.add("brief", [](double) { return 1; });
    brief.add("long", [](double) { return 100; });
    auto expensive = [](int n, mt19937&) { return work(5000), Numbers(n); };
    const string repeated =
        "brief: very short runs that repeat the same few inputs, so they look "
        "too "
        "fast: do more in one run, such as n lookups\n";
    const string text = brief.race.over_sizes({1}, expensive).text();
    check_equal(has(text, repeated), true, "repeated inputs");
    check_equal(has(brief.race.over_sizes({1}, zeros).text(), "repeat"), false,
                "enough different inputs");
}

// ----------------------------------------------------------------- Errors
void check_errors() {
    auto is_invalid = [](auto function, const string& name) {
        const string error = error_of(function);
        check_equal(error.substr(0, 9), string("invalid: "), name);
    };
    FakeRace fake;
    is_invalid([&] { return fake.race.over_sizes({1}, zeros); },
               "no algorithm");
    is_invalid(
        [&] {
            return fake.race.over_inputs(1, {
                                                {"zeros", zeros}
            });
        },
        "no algorithm in a ranking");
    fake.add("a", [](double) { return 1; });
    fake.add("b", [](double) { return 1; });
    is_invalid([&] { fake.add("a", [](double) { return 1; }); }, "equal names");
    is_invalid([&] { return fake.race.over_sizes({}, zeros); }, "no size");
    is_invalid([&] { return fake.race.over_sizes({0, 1}, zeros); }, "size 0");
    is_invalid([&] { return fake.race.over_sizes({2, 1}, zeros); },
               "sizes go down");
    is_invalid([&] { return fake.race.over_sizes({2, 2}, zeros); },
               "a size twice");
    is_invalid(
        [&] {
            return fake.race.over_inputs(0, {
                                                {"zeros", zeros}
            });
        },
        "ranking with size 0");
    is_invalid([&] { return fake.race.over_inputs(1, {}); },
               "no kind of input");
    is_invalid([&] { return fake.race.crossover("a", "c", 1, 9, zeros); },
               "unknown name");
    is_invalid([&] { return fake.race.crossover("a", "a", 1, 9, zeros); },
               "the same name twice");
    is_invalid([&] { return fake.race.crossover("a", "b", 9, 9, zeros); },
               "low = high");
    is_invalid([&] { return fake.race.crossover("a", "b", 9, 1, zeros); },
               "low > high");
    is_invalid([&] { return fake.race.crossover("a", "b", 0, 9, zeros); },
               "low = 0");
    is_invalid([&] { return fake.race.crossover("a", "b", 8, 9, zeros); },
               "fewer than three sizes");
    is_invalid([] { FakeRace race({.target_seconds = 0}); }, "no target");
    is_invalid([] { FakeRace race({.target_seconds = NAN}); },
               "target is no number");
    is_invalid([] { FakeRace race({.max_run = -1}); }, "negative max_run");
    is_invalid([] { FakeRace race({.threads = -1}); }, "negative threads");
}

// ----------------------------------------------------------------- Makers
void check_makers() {
    mt19937 a(1);
    mt19937 b(1);
    mt19937 c(1);
    mt19937 d(1);
    auto random = random_numbers(500, a);
    check_equal(random.size(), size_t{500}, "random size");
    check_equal(is_sorted(random.begin(), random.end()), false, "random order");
    sort(random.begin(), random.end());
    check_equal(sorted_numbers(500, b), random, "sorted, the same numbers");
    reverse(random.begin(), random.end());
    check_equal(reversed_numbers(500, c), random, "reversed, the same numbers");
    const auto few = few_values(500, d);
    check_equal(set(few.begin(), few.end()).size(), size_t{10}, "ten values");
}

// clang may remove a pure function if nobody uses its result
auto slow_sum(int n) -> int {
    return n < 2 ? n : slow_sum(n - 1) + slow_sum(n - 2);
}

// Real time, only to see that it runs
void check_real_clock() {
    Race<Numbers> race({.target_seconds = 0.001});
    race.add("std::sort", [](auto& nums) { sort(nums.begin(), nums.end()); });
    const auto growth = race.over_sizes({100, 200}, random_numbers);
    check_equal(*growth.seconds[1][0] > 1e-9, true, "real clock");

    // 10,000 additions and more take at least 1 us
    Race<int> unused({.target_seconds = 0.001});
    unused.add("sum", [](int& n) { return slow_sum(n); });
    auto twenty = [](int, mt19937&) { return 20; };
    check_equal(*unused.over_sizes({1}, twenty).seconds[0][0] > 1e-6, true,
                "form 1: the work is not removed");
}

void self_check() {
    check_growth();
    check_wide_numbers();
    check_too_slow_sizes();
    check_ranking();
    check_too_slow_inputs();
    check_statistics();
    check_rounds();
    check_position();
    check_warm_up();
    check_expensive_inputs();
    check_what_is_timed();
    check_seed();
    check_forms();
    check_crossover_rules();
    check_crossover_race();
    check_threads();
    check_warnings();
    check_errors();
    check_makers();
    check_real_clock();
}
}  // namespace

auto main() -> int { return run_tests(self_check); }
