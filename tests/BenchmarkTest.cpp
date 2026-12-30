// Tests of utils/benchmark.hpp. They use a clock that the algorithms move
// forward themselves, so no result depends on the speed of the computer. The
// counters of the processor are replaced in the same way.

#include "utils/benchmark.hpp"
#include "utils/check.hpp"
#include "utils/logger.hpp"
#include "utils/randomNumbers.hpp"

#include <array>
#include <cerrno>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <thread>

#ifdef __linux__
#include <linux/perf_event.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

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

// A benchmark whose algorithms only take the given time
class FakeBenchmark {
  public:

    explicit FakeBenchmark(BenchmarkOptions options = {})
        : benchmark(options, fake_clock) {}

    template <typename Cost>
    void add(const string& name, Cost cost) {
        benchmark.add(name, [cost](const Numbers& nums) {
            work(cost(static_cast<double>(nums.size())));
            return 0;
        });
    }

    Benchmark<Numbers, int> benchmark;
};

auto zeros(int n, mt19937& /*generator*/) -> Numbers { return Numbers(n); }

// ---------------------------------------------------------------- Growth
void check_growth() {
    FakeBenchmark fake;
    fake.add("linear", [](double n) { return n; });
    fake.add("square", [](double n) { return n * n / 100; });
    fake.add("n log n", [](double n) { return n * log2(n) / 10; });
    auto growth = fake.benchmark.over_sizes({32, 64, 128, 256}, zeros);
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

    FakeBenchmark close;
    close.add("fib", [](double n) { return pow(1.6, n); });
    const auto text =
        close.benchmark.over_sizes({10, 11, 12, 13}, zeros).text();
    check_equal(has(text, "x1.60 per n"), true, "factor per step");
    check_equal(has(text, "When n doubles"), false, "no hint without doubling");

    FakeBenchmark two;
    two.add("linear", [](double n) { return n; });
    check_equal(has(two.benchmark.over_sizes({10, 20}, zeros).text(), "grows"),
                false, "two sizes are not enough for the slope");
    check_equal(
        has(two.benchmark.over_sizes({10, 30, 90}, zeros).text(), "doubles"),
        false, "no hint for other steps");

    FakeBenchmark names;
    names.add("a name that is longer than a column",
              [](double n) { return n; });
    names.add("b", [](double n) { return n; });
    auto wide = names.benchmark.over_sizes({10, 20}, zeros);
    wide.warnings.clear();
    const string wide_text = wide.text();
    check_equal(wide_text.substr(0, wide_text.find('\n')),
                string("     n  a name that is longer than a column") +
                    string(17, ' ') + "b",
                "long names");
}

void check_wide_numbers() {
    FakeBenchmark fake;
    fake.add("a", [](double n) { return n < 100 ? 0.1 : 200; });
    auto growth = fake.benchmark.over_sizes({10, 1'000'000}, zeros);
    growth.warnings.clear();
    check_equal(growth.text(),
                string("       n                 a\n"
                       "      10     100 ns\n"
                       " 1000000   200.0 us  x2000\n"),
                "large sizes and factors");
}

void check_too_slow_sizes() {
    FakeBenchmark fake({.max_run = 0.001});
    int slow_runs = 0;
    fake.add("fast", [](double n) { return n; });
    fake.add("slow", [&](double n) {
        slow_runs++;
        return n * n;
    });
    // 100 us, 400 us, 1.6 ms
    auto growth = fake.benchmark.over_sizes({10, 20, 40, 80}, zeros);
    check_equal(growth.seconds[1][1].has_value(), true, "20 is measured");
    check_equal(growth.seconds[2][1].has_value(), false, "40 is too slow");
    check_equal(growth.seconds[3][1].has_value(), false, "80 is skipped");
    check_equal(growth.seconds[3][0].has_value(), true, "the others go on");
    growth.warnings.clear();
    check_equal(has(growth.text(), "    40    40.0 us   x2.0          -\n"),
                true, "a dash in the table");
    slow_runs = 0;
    (void)fake.benchmark.over_sizes({40, 80}, zeros);
    check_equal(slow_runs, 1, "one run is enough to see it");
}

// ---------------------------------------------------------------- Ranking
void check_ranking() {
    FakeBenchmark fake;
    fake.add("slow", [](double) { return 250; });
    fake.add("twin a", [](double) { return 40; });
    fake.add("best", [](double) { return 20; });
    fake.add("twin b", [](double) { return 40; });
    auto ranking =
        fake.benchmark.over_inputs(5, {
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
    Benchmark<Numbers, int> benchmark({.max_run = 0.001}, fake_clock);
    benchmark.add("fast", [](const Numbers&) { return work(30), 0; });
    benchmark.add("picky", [](const Numbers& nums) {
        return work(nums[0] == 1 ? 5000 : 10), 0;
    });
    auto ones = [](int n, mt19937&) { return Numbers(n, 1); };
    auto ranking =
        benchmark.over_inputs(3, {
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

    // The range must contain the true factor 1.5 in about 95 of 100 benchmarks
    mt19937 generator(7);
    uniform_real_distribution<double> noise(0.8, 1.2);
    int hits = 0;
    int equal = 0;
    for (int i = 0; i < 100; i++) {
        // About 20 rounds
        FakeBenchmark fake({.target_seconds = 0.0024});
        fake.add("a", [&](double) { return 100 * noise(generator); });
        fake.add("b", [&](double) { return 150 * noise(generator); });
        fake.add("a again", [&](double) { return 100 * noise(generator); });
        const auto ranking =
            fake.benchmark.over_inputs(1, {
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

auto log_benchmark(const vector<LogCost>& costs,
                   BenchmarkOptions options = {}) -> Log {
    Log log;
    bool is_fresh = true;
    Benchmark<Item> benchmark(options, fake_clock);
    for (const auto& [name, microseconds] : costs) {
        benchmark.add(name, [&log, &is_fresh, name, microseconds](Item& item) {
            is_fresh = is_fresh && !item.is_changed;
            item.is_changed = true;
            log.inputs[name].push_back(item.id);
            log.runs.push_back(name);
            work(microseconds);
        });
    }
    (void)benchmark.over_sizes({1}, items);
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
    auto log = log_benchmark({
        {"a", 2},
        {"b", 3}
    });
    auto a = measured(log.inputs["a"]);
    auto b = measured(log.inputs["b"]);
    check_equal(a.size(), size_t{2000}, "200 rounds of 10 inputs");
    check_equal(a, b, "equal inputs for all");
    check_equal(set(a.begin(), a.end()).size(), a.size(), "always new inputs");

    // One input per round: the second round of a pair has the reverse order
    log = log_benchmark({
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
    log = log_benchmark({
        {"a", 1000},
        {"b", 1000}
    });
    check_equal(measured(log.inputs["a"]).size(), size_t{100}, "target");
    // 50 ms are more than the target allows, but 10 rounds are the minimum
    log = log_benchmark({
        {"a", 50000}
    });
    check_equal(measured(log.inputs["a"]).size(), size_t{10}, "at least 10");
    log = log_benchmark(
        {
            {"a", 1000}
    },
        {.target_seconds = 0.05});
    check_equal(measured(log.inputs["a"]).size(), size_t{50}, "smaller target");

    // The slow one may take 10 ms per round, so 2 runs of 4 ms. The fast one
    // needs 20 runs of 1 us, all with different inputs
    log = log_benchmark({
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
    log = log_benchmark(
        {
            {"a", 1}
    },
        {.target_seconds = 1e-4});
    a = measured(log.inputs["a"]);
    check_equal(a.size() >= 200, true, "20 inputs per round");
    check_equal(set(a.begin(), a.end()).size(), a.size(), "small target");

    // Free: the longest list. The sixth run is the first one after the warm-up,
    // and the whole list exists by then
    Benchmark<int, int> longest({}, fake_clock);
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
    Benchmark<int, int> benchmark({}, fake_clock);
    for (const char* name : {"a", "b"}) {
        benchmark.add(
            name, [&runs](int) { return work(runs++ % 2 == 0 ? 90 : 40), 0; });
    }
    auto one = [](int, mt19937&) { return 1; };
    const auto ranking = benchmark.over_inputs(1, {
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
    Benchmark<int, int> estimate({.target_seconds = 0.001}, fake_clock);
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
    Benchmark<int, int> late({.max_run = 0.001}, fake_clock);
    late.add("a", [&](int id) { return work(id == 5 ? 2000 : 10), 0; });
    check_equal(late.over_sizes({1}, counting).seconds[0][0].has_value(), false,
                "every run of the warm-up can be too slow");
    made = 0;
    Benchmark<int, int> wrong({}, fake_clock);
    wrong.add("a", [](int) { return work(10), 0; });
    wrong.add("b", [](int id) { return work(10), id == 5 ? 1 : 0; });
    check_equal(
        error_of([&] { return wrong.over_sizes({1}, counting); }),
        string("logic: Benchmark: a and b give different results for n = 1"),
        "every result of the warm-up is compared");

    // The warm-up has inputs of its own, and other sizes have other inputs
    set<unsigned> ids;
    int count = 0;
    Benchmark<Item> benchmark({}, fake_clock);
    benchmark.add("a", [&](Item& item) {
        ids.insert(item.id);
        count++;
        work(1000);
    });
    (void)benchmark.over_sizes({1, 2}, items);
    check_equal(ids.size(), static_cast<size_t>(count), "all inputs differ");
}

void check_expensive_inputs() {
    // An input takes 5 ms, a search in it 1 us. A list of 20 would be 100 ms
    // and a lot of memory, so the list has 2
    Benchmark<Numbers, int> benchmark({}, fake_clock);
    int made = 0;
    int runs = 0;
    benchmark.add("search", [&](const Numbers&) { return runs++, work(1), 0; });
    (void)benchmark.over_sizes({4}, [&](int n, mt19937&) {
        made++;
        work(5000);
        return Numbers(n);
    });
    check_equal(made, 5 + 20, "10 rounds of 2 inputs");
    check_equal(runs, 5 + 200, "each round still takes 20 us");

    // Building takes 5 ms too, so there is no room for repeats
    made = 0;
    runs = 0;
    Benchmark<int, int> builds({}, fake_clock);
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

    Benchmark<Slow> changes({}, fake_clock);
    changes.add("changes", [](Slow&) { work(40); });
    auto maker = [](int, mt19937&) { return work(500), Slow(); };
    auto time_of = [](const auto& growth) {
        return benchmark_detail::time_text(*growth.seconds[0][0]);
    };
    check_equal(time_of(changes.over_sizes({1}, maker)), string("40.0 us"),
                "form 1: only the algorithm");

    Benchmark<int, Slow> results({}, fake_clock);
    results.add("results", [](int) { return work(60), Slow(); });
    auto number = [](int n, mt19937&) { return n; };
    check_equal(time_of(results.over_sizes({1}, number)), string("60.0 us"),
                "form 2: not the end of the results");

    Benchmark<Slow, int> builds({}, fake_clock);
    builds.add(
        "builds", [](const Slow&) { return work(700), 1; },
        [](int& built, const Slow&) { return work(50), built; });
    check_equal(time_of(builds.over_sizes({1}, maker)), string("50.0 us"),
                "form 3: only the function");
}

// ------------------------------------------------------------------- Seed
void check_seed() {
    auto inputs_of = [](BenchmarkOptions options, double factor = 1) {
        auto log = log_benchmark(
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
    const auto ones = log_benchmark({
        {"a", 20}
    });
    const auto tens = log_benchmark({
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
    const BenchmarkOptions quick = {.target_seconds = 0.001};

    Benchmark<Numbers> sorts(quick);
    sorts.add("std::sort", [](auto& nums) { sort(nums.begin(), nums.end()); });
    sorts.add("stable", [](auto& nums) {
        stable_sort(nums.begin(), nums.end());
        return 5;  // a result that nobody asked for
    });
    check_equal(
        error_of([&] { return sorts.over_sizes({1, 9}, random_numbers()); }),
        string("none"), "form 1, equal");
    sorts.add("broken", [](auto& nums) { nums.back()++; });
    check_equal(
        error_of([&] { return sorts.over_sizes({9}, sorted_numbers()); }),
        string("logic: Benchmark: std::sort and broken give different results "
               "for n = 9"),
        "form 1, different");

    Benchmark<int, bool> even(quick);
    even.add("modulo", [](int n) { return n % 2 == 0; });
    even.add("bit", [](const int& n) { return (n & 1) == 0; });
    auto number = [](int n, mt19937&) { return n; };
    check_equal(error_of([&] { return even.over_sizes({4, 5}, number); }),
                string("none"), "form 2, equal");
    even.add("always", [](int) { return true; });
    check_equal(
        error_of([&] { return even.over_sizes({4, 5}, number); }),
        string("logic: Benchmark: modulo and always give different results "
               "for n = 5"),
        "form 2, different");
    check_equal(
        error_of([&] { return even.crossover("bit", "always", 1, 9, number); }),
        string("logic: Benchmark: bit and always give different results for "
               "n = 1"),
        "crossover compares too");

    Benchmark<Numbers, int> lookups(quick);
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
        error_of([&] { return lookups.over_sizes({3, 30}, random_numbers()); }),
        string("none"), "form 3 gets the tree and the input");

    Benchmark<int, Path> paths(quick);
    paths.add("up", [](int n) { return Path{n, 1}; });
    paths.add("down", [](int n) { return Path{n, 2}; });
    check_equal(
        has(error_of([&] { return paths.over_sizes({4}, number); }),
            "logic: Benchmark: the results have no ==, so say with same_if()"),
        true, "a type without ==");
    paths.same_if(
        [](const auto& a, const auto& b) { return a.length == b.length; });
    check_equal(error_of([&] { return paths.over_sizes({4}, number); }),
                string("none"), "same_if");

    Benchmark<int, tuple<Path, int>> tuples(quick);
    tuples.add("a", [](int n) { return tuple(Path{n, 1}, n); });
    tuples.same_if([](auto& a, auto& b) { return get<1>(a) == get<1>(b); });
    check_equal(error_of([&] { return tuples.over_sizes({4}, number); }),
                string("none"), "a tuple with a type without ==");

    Benchmark<int, vector<Path>> lists(quick);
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

void check_crossover_benchmark() {
    FakeBenchmark fake;
    fake.add("square", [](double n) { return n * n; });
    fake.add("linear", [](double n) { return 30 * n; });
    auto text_of = [&](const auto& benchmark, const char* a, const char* b,
                       int high) {
        auto result = benchmark.crossover(a, b, 8, high, zeros);
        result.warnings.clear();
        return result.text();
    };
    const string expected =
        "linear is faster from n = 32 on, square up to n = 27 (tested 8 to "
        "100)\n";
    check_equal(text_of(fake.benchmark, "square", "linear", 100), expected,
                "benchmark");
    check_equal(text_of(fake.benchmark, "linear", "square", 100), expected,
                "swapped");

    // From 38 on, square takes more than 1.1 ms. From 128 on, linear does too
    FakeBenchmark slow({.max_run = 0.0011});
    slow.add("square", [](double n) { return n * n; });
    slow.add("linear", [](double n) { return 10 * n; });
    check_equal(text_of(slow.benchmark, "square", "linear", 200),
                string("linear is faster from n = 11 on, square up to n = 8 "
                       "(tested 8 to 108)\n"),
                "too slow: one loses, both end the test");
    // The one that is too slow loses, also if it was never compared
    FakeBenchmark never({.max_run = 0.001});
    never.add("slow", [](double) { return 2000; });
    never.add("fast", [](double) { return 10; });
    check_equal(text_of(never.benchmark, "slow", "fast", 20),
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
    auto run = [&](BenchmarkOptions options, bool throws = false,
                   const string& kind = "sizes") {
        options.target_seconds = 0.001;
        Benchmark<int, int> benchmark(options, fake_clock);
        benchmark.add("threads", [&](int) {
            work(100);
            openmp = openmp_threads();
            tbb = global_control::active_value(kTbb);
            if (throws) { throw runtime_error("stop"); }
            return 0;
        });
        benchmark.add("other", [](int) { return work(100), 0; });
        auto number = [](int n, mt19937&) { return n; };
        if (kind == "sizes") { (void)benchmark.over_sizes({1}, number); }
        if (kind == "inputs") {
            (void)benchmark.over_inputs(1, {
                                               {"n", number}
            });
        }
        if (kind == "crossover") {
            (void)benchmark.crossover("threads", "other", 1, 4, number);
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
    FakeBenchmark steady;
    steady.add("steady", [](double) { return 100; });
    const string calm = steady.benchmark.over_sizes({1}, zeros).text();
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
    check_equal(BenchmarkOptions{}.max_run, 0.1, "default of max_run");

    int run = 0;
    FakeBenchmark shaky;
    shaky.add("steady", [](double) { return 100; });
    shaky.add("shaky", [&](double) { return ++run / 4 % 2 == 0 ? 100 : 150; });
    const string warning =
        "shaky: times differ by more than 20% between rounds: other programs, "
        "or "
        "inputs that are not equally hard\n";
    check_equal(has(shaky.benchmark.over_sizes({1, 2}, zeros).text(), warning),
                true, "growth warns");
    check_equal(has(shaky.benchmark
                        .over_inputs(1,
                                     {
                                         {"zeros", zeros}
    })
                        .text(),
                    warning),
                true, "ranking warns");
    check_equal(
        has(shaky.benchmark.crossover("shaky", "steady", 1, 9, zeros).text(),
            warning),
        true, "crossover warns");

    // Inputs that take long to make, and runs of 1 us
    FakeBenchmark brief;
    brief.add("brief", [](double) { return 1; });
    brief.add("long", [](double) { return 100; });
    auto expensive = [](int n, mt19937&) { return work(5000), Numbers(n); };
    const string repeated =
        "brief: very short runs that repeat the same few inputs, so they look "
        "too "
        "fast: do more in one run, such as n lookups\n";
    const string text = brief.benchmark.over_sizes({1}, expensive).text();
    check_equal(has(text, repeated), true, "repeated inputs");
    check_equal(has(brief.benchmark.over_sizes({1}, zeros).text(), "repeat"),
                false, "enough different inputs");
}

// ----------------------------------------------------------------- Errors
void check_errors() {
    auto is_invalid = [](auto function, const string& name) {
        const string error = error_of(function);
        check_equal(error.substr(0, 9), string("invalid: "), name);
    };
    FakeBenchmark fake;
    is_invalid([&] { return fake.benchmark.over_sizes({1}, zeros); },
               "no algorithm");
    is_invalid(
        [&] {
            return fake.benchmark.over_inputs(1, {
                                                     {"zeros", zeros}
            });
        },
        "no algorithm in a ranking");
    fake.add("a", [](double) { return 1; });
    fake.add("b", [](double) { return 1; });
    is_invalid([&] { fake.add("a", [](double) { return 1; }); }, "equal names");
    is_invalid([&] { return fake.benchmark.over_sizes({}, zeros); }, "no size");
    is_invalid([&] { return fake.benchmark.over_sizes({0, 1}, zeros); },
               "size 0");
    is_invalid([&] { return fake.benchmark.over_sizes({2, 1}, zeros); },
               "sizes go down");
    is_invalid([&] { return fake.benchmark.over_sizes({2, 2}, zeros); },
               "a size twice");
    is_invalid(
        [&] {
            return fake.benchmark.over_inputs(0, {
                                                     {"zeros", zeros}
            });
        },
        "ranking with size 0");
    is_invalid([&] { return fake.benchmark.over_inputs(1, {}); },
               "no kind of input");
    is_invalid([&] { return fake.benchmark.crossover("a", "c", 1, 9, zeros); },
               "unknown name");
    is_invalid([&] { return fake.benchmark.crossover("a", "a", 1, 9, zeros); },
               "the same name twice");
    is_invalid([&] { return fake.benchmark.crossover("a", "b", 9, 9, zeros); },
               "low = high");
    is_invalid([&] { return fake.benchmark.crossover("a", "b", 9, 1, zeros); },
               "low > high");
    is_invalid([&] { return fake.benchmark.crossover("a", "b", 0, 9, zeros); },
               "low = 0");
    is_invalid([&] { return fake.benchmark.crossover("a", "b", 8, 9, zeros); },
               "fewer than three sizes");
    is_invalid([] { FakeBenchmark benchmark({.target_seconds = 0}); },
               "no target");
    is_invalid([] { FakeBenchmark benchmark({.target_seconds = NAN}); },
               "target is no number");
    is_invalid([] { FakeBenchmark benchmark({.max_run = -1}); },
               "negative max_run");
    is_invalid([] { FakeBenchmark benchmark({.threads = -1}); },
               "negative threads");
}

// ----------------------------------------------------------------- Makers
void check_makers() {
    mt19937 a(1);
    mt19937 b(1);
    mt19937 c(1);
    mt19937 d(1);
    auto random = random_numbers()(500, a);
    check_equal(random.size(), size_t{500}, "random size");
    check_equal(is_sorted(random.begin(), random.end()), false, "random order");
    sort(random.begin(), random.end());
    check_equal(sorted_numbers()(500, b), random, "sorted, the same numbers");
    reverse(random.begin(), random.end());
    check_equal(reversed_numbers()(500, c), random,
                "reversed, the same numbers");
    const auto few = few_values()(500, d);
    check_equal(set(few.begin(), few.end()).size(), size_t{10}, "ten values");

    const auto dice = random_numbers({.min = 1, .max = 6})(500, d);
    check_equal(set(dice.begin(), dice.end()), set{1, 2, 3, 4, 5, 6}, "range");
    mt19937 e(1);
    mt19937 f(1);
    mt19937 g(1);
    auto small = random_numbers({.min = -5, .max = 5})(500, e);
    sort(small.begin(), small.end());
    check_equal(sorted_numbers({.min = -5, .max = 5})(500, f), small,
                "sorted range");
    reverse(small.begin(), small.end());
    check_equal(reversed_numbers({.min = -5, .max = 5})(500, g), small,
                "reversed range");
}

// clang may remove a pure function if nobody uses its result
auto slow_sum(int n) -> int {
    return n < 2 ? n : slow_sum(n - 1) + slow_sum(n - 2);
}

// Real time, only to see that it runs
void check_real_clock() {
    Benchmark<Numbers> benchmark({.target_seconds = 0.001});
    benchmark.add("std::sort",
                  [](auto& nums) { sort(nums.begin(), nums.end()); });
    const auto growth = benchmark.over_sizes({100, 200}, random_numbers());
    check_equal(*growth.seconds[1][0] > 1e-9, true, "real clock");

    // 10,000 additions and more take at least 1 us
    Benchmark<int> unused({.target_seconds = 0.001});
    unused.add("sum", [](int& n) { return slow_sum(n); });
    auto twenty = [](int, mt19937&) { return 20; };
    check_equal(*unused.over_sizes({1}, twenty).seconds[0][0] > 1e-6, true,
                "form 1: the work is not removed");
}

// --------------------------------------------------------------- Counters
using benchmark_detail::Event;
using EventCounts = array<double, benchmark_detail::kEvents>;

auto at(EventCounts& counts, Event event) -> double& {
    return counts[static_cast<size_t>(event)];
}

// Counters that the algorithms move forward themselves. Every reading costs
// something too, as on a real processor.
class FakePerf : public benchmark_detail::PerfSystem {
  public:

    // From an algorithm, a maker or a build function
    void add(Event event, double count) {
        for (auto& [leader, set] : sets_) {
            if (set.is_on) { at(set.counts, event) += count; }
        }
    }

    auto open(Event event, int leader) -> int override {
        if (errors.contains(event)) { return -errors[event]; }
        if (open_fds.size() >= most_fds) { return -EMFILE; }
        const int fd = next_++;
        if (leader < 0) {
            sets_[fd] = {{event}, {}, 0, 0, false};
        } else {
            if (sets_[leader].events.size() >= free_counters) {
                return -EINVAL;
            }
            sets_[leader].events.push_back(event);
        }
        open_fds.insert(fd);
        return fd;
    }

    void close(int fd) override {
        open_fds.erase(fd);
        sets_.erase(fd);
    }

    void turn(int leader, bool on) override {
        sets_[leader].is_on = on;
        log += on ? "on " : "off ";
        most_on = max(most_on, on_count());
    }

    auto read(int leader,
              benchmark_detail::PerfReading& reading) -> bool override {
        readings++;
        auto& set = sets_[leader];
        if (!set.is_on) { read_while_off = true; }
        for (size_t i = 0; i < set.events.size(); i++) {
            reading.values[i] =
                static_cast<uint64_t>(at(set.counts, set.events[i]));
        }
        set.enabled += 100;
        // Linux also accepts a set that never runs
        const bool is_blocked = set.events.size() > unused_counters;
        set.running += is_blocked ? 0 : readings > shared_from ? 50 : 100;
        reading.enabled = set.enabled;
        reading.running = set.running;
        // The rest of this reading is counted already
        const double jitter = array{0, -1, 1, 0, 0}[readings % 5];
        const bool is_first = readings < 10;
        // The two sets do not cost the same
        const bool has_writes = set.events.back() == Event::L3_WRITES;
        add(Event::INSTRUCTIONS, is_first ? 900 : has_writes ? 150 : 100);
        add(Event::CYCLES, is_first ? 900 : 200);
        add(Event::BRANCH_MISSES, (is_first ? 9 : 2) + jitter);
        return readings <= fails_from;
    }

    auto paranoid() -> optional<int> override { return level; }

    auto knows_l3_events() -> bool override { return is_intel; }

    auto caches() -> string override { return "L1 48 KB, L3 24 MB"; }

    auto other_threads_seconds() -> double override { return others; }

    [[nodiscard]] auto on_count() const -> int {
        int count = 0;
        for (const auto& [leader, set] : sets_) {
            count += set.is_on ? 1 : 0;
        }
        return count;
    }

    map<Event, int> errors;     // for events that cannot be opened
    size_t free_counters = 99;  // for one set
    optional<int> level = 2;
    bool is_intel = true;
    size_t most_fds = 99;
    size_t unused_counters = 99;  // the others are in use all of the time
    int shared_from = 1'000'000;  // readings until another program counts too
    int fails_from = 1'000'000;
    double others = 0;

    string log;
    set<int> open_fds;
    int most_on = 0;
    int readings = 0;
    bool read_while_off = false;

  private:

    struct Set {
        vector<Event> events;
        EventCounts counts{};
        uint64_t enabled = 0;
        uint64_t running = 0;
        bool is_on = false;
    };

    map<int, Set> sets_;
    int next_ = 10;
};

// One counting benchmark whose algorithm "a" does what work_on says
template <typename Function>
auto count_one(const shared_ptr<FakePerf>& perf, Function work_on,
               BenchmarkOptions options = {}) -> benchmark_detail::Counts {
    Benchmark<Item, int> benchmark(options, fake_clock, perf);
    benchmark.add("a", [&](const Item& item) {
        work(100);
        work_on(item);
        return 0;
    });
    auto counts = benchmark.counters(1, {
                                            {"items", items}
    });
    counts.warnings.erase(remove(counts.warnings.begin(), counts.warnings.end(),
                                 "not optimized, use ./r -f"),
                          counts.warnings.end());
    return counts;
}

auto row_of(const benchmark_detail::Counts& counts)
    -> const benchmark_detail::CountRow& {
    return counts.kinds[0].rows[0];
}

void check_count_text() {
    using benchmark_detail::Count;
    using benchmark_detail::count_text;
    auto text = [](double value) { return count_text(Count{value, false}); };
    check_equal(text(0), string("0"), "a true zero");
    check_equal(text(0.04), string("<0.1"), "nearly zero");
    check_equal(text(0.1), string("0.1"), "one decimal");
    check_equal(text(9.94), string("9.9"), "below 10");
    check_equal(text(9.96), string("10"), "rounded to 10");
    check_equal(text(999.4), string("999"), "below 1000");
    check_equal(text(999.6), string("1.00k"), "rounded to 1000");
    check_equal(text(9143), string("9.14k"), "thousands");
    check_equal(text(12'430), string("12.4k"), "ten thousands");
    check_equal(text(717'000), string("717k"), "hundred thousands");
    check_equal(text(999'600), string("1.00M"), "rounded to a million");
    check_equal(text(12.4e6), string("12.4M"), "millions");
    check_equal(text(3.21e9), string("3.21G"), "billions");
    check_equal(text(4.5e12), string("4500G"), "more than that");
    check_equal(count_text(Count{1.2, true}), string("~1.2"), "unreliable");
    check_equal(count_text(Count{}), string("-"), "missing");

    using benchmark_detail::count_of;
    check_equal(count_text(count_of({0, 0, 0, 1, 1}, 1)), string("0"),
                "a spread of 1 is fine");
    check_equal(count_text(count_of({90, 0, 0, 40, 0}, 1)), string("~0"),
                "a large spread around 0");
    check_equal(count_text(count_of({100, 100, 100, 124, 76}, 1)),
                string("100"), "24% are fine");
    check_equal(count_text(count_of({100, 100, 74, 126, 74}, 1)),
                string("~100"), "52% are not");
    check_equal(count_text(count_of({-3, -2, -2}, 1)), string("0"),
                "never below 0");
}

void check_count_table() {
    auto perf = make_shared<FakePerf>();
    // One maximum run is 1 ms, so "huge" does not take part
    Benchmark<Numbers, int> benchmark({.max_run = 0.001}, fake_clock, perf);
    benchmark.add("std::sort", [&](const Numbers& nums) {
        work(nums[0] == 1 ? 150 : 20);
        perf->add(Event::INSTRUCTIONS, 3230);
        perf->add(Event::CYCLES, 4614);
        perf->add(Event::BRANCH_MISSES, 160);
        return 0;
    });
    int runs = 0;
    benchmark.add("insertion", [&](const Numbers& nums) {
        work(nums[0] == 1 ? 106 : 70);
        perf->add(Event::INSTRUCTIONS, 9140);
        perf->add(Event::CYCLES, 3515);
        perf->add(Event::BRANCH_MISSES, 75);
        // Different in every other pair of groups, five pairs for each kind
        if (perf->on_count() > 0) {
            const int pair = runs++ % 320 / 64;
            perf->add(Event::L1_MISSES, pair % 2 == 0 ? 50 : 0);
        }
        perf->add(Event::L2_READS, 1'000);
        perf->add(Event::L2_WRITES, 500);
        perf->add(Event::L3_READS, 7);
        perf->add(Event::L3_WRITES, 4);
        return 0;
    });
    benchmark.add("huge", [](const Numbers&) { return work(5000), 0; });
    auto ones = [](int n, mt19937&) { return Numbers(n, 1); };
    auto counts = benchmark.counters(64, {
                                             {"ones",  ones },
                                             {"zeros", zeros}
    });
    counts.warnings.clear();
    check_equal(
        fmt::format("{}", counts),
        string("Counters per run, n = 64\n"
               "Caches: L1 48 KB, L3 24 MB\n"
               "\n"
               "ones               time  instructions  per cycle  branch misses"
               "  L1 misses  L2 misses  L3 misses\n"
               "insertion      106.0 us         9.14k        2.6             75"
               "        ~50      1.50k         11\n"
               "std::sort      150.0 us         3.23k        0.7            160"
               "          0          0          0\n"
               "huge        not measured, one run takes longer than 0.001 s\n"
               "\n"
               "zeros              time  instructions  per cycle  branch misses"
               "  L1 misses  L2 misses  L3 misses\n"
               "std::sort       20.0 us         3.23k        0.7            160"
               "          0          0          0\n"
               "insertion       70.0 us         9.14k        2.6             75"
               "        ~50      1.50k         11\n"
               "huge        not measured, one run takes longer than 0.001 s\n"
               "\n"
               "~ varies a lot between groups of runs\n"),
        "the whole table");
    check_equal(perf->open_fds.size(), size_t{0}, "all counters are closed");
    check_equal(perf->most_on, 1, "one set of counters at a time");
    check_equal(perf->read_while_off, false, "read only while they are on");
}

// What happens between "on" and "off", for each form
struct Tracked {
    explicit Tracked(FakePerf* perf) : perf(perf) { note("make"); }

    Tracked(const Tracked& other) : perf(other.perf) { note("copy"); }

    ~Tracked() = default;
    Tracked(Tracked&&) = delete;
    auto operator=(const Tracked&) -> Tracked& = default;
    auto operator=(Tracked&&) -> Tracked& = delete;

    void note(const string& what) const {
        perf->log += what + ' ';
        perf->add(Event::INSTRUCTIONS, what == "run" ? 7 : 5000);
    }

    auto operator==(const Tracked& /*other*/) const -> bool { return true; }

    FakePerf* perf;
};

void check_long_names() {
    Benchmark<Item, int> benchmark({.max_run = 0.001}, fake_clock,
                                   make_shared<FakePerf>());
    benchmark.add("bubble sort with flag",
                  [](const Item&) { return work(5e3), 0; });
    const auto counts = benchmark.counters(1, {
                                                  {"items", items}
    });
    check_equal(has(counts.text(), "bubble sort with flag not measured"), true,
                "a space after a long name");
}

void check_count_order() {
    auto perf = make_shared<FakePerf>();
    auto maker = [&](int, mt19937&) { return Tracked(perf.get()); };
    auto check = [&](const auto& benchmark, const string& once,
                     const string& name) {
        perf->log.clear();
        const auto counts = benchmark.counters(1, {
                                                      {"tracked", maker}
        });
        string log = perf->log;
        // First, two trials and twice the cost of counting
        for (int i = 0; i < 4; i++) {
            log = log.substr(log.find("off ") + 4);
        }
        log = log.substr(log.find("on "));
        string expected = "on ";
        for (int i = 0; i < 32; i++) {
            expected += once;
        }
        expected += "off ";
        string all;
        for (int i = 0; i < 10; i++) {
            all += expected;
        }
        check_equal(log == all, true, name + ": order");
        check_equal(*row_of(counts).instructions.value, 7.0,
                    name + ": only the run is counted");
    };

    Benchmark<Tracked> changes({}, fake_clock, perf);
    changes.add("a", [](Tracked& input) { work(100), input.note("run"); });
    check(changes, "make copy run ", "form 1");

    Benchmark<Tracked, int> returns({}, fake_clock, perf);
    returns.add("a", [](const Tracked& input) {
        return work(100), input.note("run"), 0;
    });
    check(returns, "make run ", "form 2");

    Benchmark<Tracked, int> builds({}, fake_clock, perf);
    builds.add(
        "a", [](const Tracked& input) { return input.note("build"), 1; },
        [](int&, const Tracked& input) {
            return work(100), input.note("run"), 0;
        });
    check(builds, "make build run ", "form 3");
}

// The inputs of the counted runs of each algorithm, and how many there were
void check_count_inputs() {
    auto perf = make_shared<FakePerf>();
    auto inputs_of = [&](const vector<LogCost>& costs, double slower = 1) {
        map<string, vector<unsigned>> inputs;
        map<string, vector<unsigned>> timed;
        Benchmark<Item, int> benchmark({}, fake_clock, perf);
        for (const auto& [name, microseconds] : costs) {
            benchmark.add(name, [&, name, microseconds](const Item& item) {
                work(microseconds * slower);
                (perf->on_count() > 0 ? inputs : timed)[name].push_back(
                    item.id);
                return 0;
            });
        }
        (void)benchmark.counters(1, {
                                        {"items", items}
        });
        set<unsigned> all;
        size_t count = 0;
        for (const auto& [name, ids] : inputs) {
            all.insert(ids.begin(), ids.end());
            count += ids.size();
        }
        check_equal(all.size(), count, "no input is counted twice");
        for (const auto& [name, ids] : timed) {
            check_equal(any_of(ids.begin(), ids.end(),
                               [&](unsigned id) { return all.contains(id); }),
                        false, "the timed inputs are not used again");
        }
        return inputs;
    };

    auto alone = inputs_of({
        {"a", 1000}
    });
    check_equal(alone["a"].size(), size_t{320}, "ten groups of 32");
    auto both = inputs_of({
        {"a", 1000},
        {"b", 1   }
    });
    check_equal(both["a"], alone["a"], "a faster rival changes nothing");
    // 0.1 s are enough for 8 runs of 12 ms
    auto slow = inputs_of(
        {
            {"a", 1000}
    },
        12);
    check_equal(slow["a"].size(), size_t{80}, "ten groups of 8");
    bool are_first = true;
    for (size_t i = 0; i < slow["a"].size(); i++) {
        are_first = are_first && slow["a"][i] == alone["a"][i / 8 * 32 + i % 8];
    }
    check_equal(are_first, true, "the first part of the larger groups");
}

void check_group_sizes() {
    auto runs_of = [](double make, double build, double run) {
        auto perf = make_shared<FakePerf>();
        int runs = 0;
        Benchmark<int, int> benchmark({}, fake_clock, perf);
        benchmark.add(
            "a", [&](int) { return work(build), 0; },
            [&](int&, int) {
                work(run);
                runs += perf->on_count();
                return 0;
            });
        (void)benchmark.counters(1, {
                                        {"n", [&](int n, mt19937&) {
                                             work(make);
                                             return n;
                                         }}
        });
        return runs;
    };
    check_equal(runs_of(1, 1, 1000), 320, "at most 32 per group");
    check_equal(runs_of(1000, 1000, 1000), 320, "32 x 3 ms fit into 0.1 s");
    check_equal(runs_of(20'000, 1, 1), 40, "a slow maker");
    check_equal(runs_of(1, 20'000, 1), 40, "a slow build");
    check_equal(runs_of(1, 1, 20'000), 40, "a slow run");
    check_equal(runs_of(300'000, 1, 1), 10, "ten inputs are the minimum");
}

void check_count_values() {
    // The cost varies by 1 around 2, which must cancel out
    auto perf = make_shared<FakePerf>();
    auto counts = count_one(perf, [](const Item&) {});
    check_equal(*row_of(counts).branch_misses.value < 0.1, true,
                "small counts are not pushed up");
    check_equal(*row_of(counts).instructions.value, 0.0, "nothing is left");
    check_equal(row_of(counts).per_cycle.value.has_value(), false,
                "no cycles are left");

    // A mean of one group is 32 / 32, the median over the groups ignores 1000
    int run = 0;
    perf = make_shared<FakePerf>();
    counts = count_one(perf, [&](const Item&) {
        if (perf->on_count() == 0) { return; }
        const int group = run / 32;
        const int place = run++ % 32;
        perf->add(Event::L1_MISSES, place == 0 ? (group < 4 ? 32000 : 32) : 0);
        perf->add(Event::INSTRUCTIONS, group < 4 ? 100 : 300);
        perf->add(Event::CYCLES, 1000);
    });
    check_equal(*row_of(counts).l1_misses.value, 1.0, "mean, then median");
    check_equal(*row_of(counts).per_cycle.value, 0.3, "ratio per group");
    check_equal(row_of(counts).per_cycle.is_shaky, true, "it varies");

    // Fewer cycles than the counting itself, which takes 200. Below half of
    // it, the ratio means nothing.
    for (int cycles : {99, 101, 199, 201}) {
        perf = make_shared<FakePerf>();
        counts = count_one(perf, [&](const Item&) {
            perf->add(Event::INSTRUCTIONS, cycles);
            perf->add(Event::CYCLES, cycles);
        });
        check_equal(row_of(counts).per_cycle.value.has_value(), cycles > 100,
                    "much shorter than the counting");
        check_equal(row_of(counts).per_cycle.is_shaky,
                    cycles > 100 && cycles < 200, "shorter than the counting");
    }

    // One unreliable half is enough
    for (Event event : {Event::L3_READS, Event::L3_WRITES}) {
        perf = make_shared<FakePerf>();
        run = 0;
        counts = count_one(perf, [&](const Item&) {
            if (perf->on_count() == 0) { return; }
            const bool is_high = run++ / 64 % 2 == 0;
            perf->add(event, is_high ? 100 : 10);
            perf->add(Event::L2_READS, 5);
        });
        check_equal(row_of(counts).l3_misses.is_shaky, true, "one half varies");
        check_equal(row_of(counts).l2_misses.is_shaky, false, "L2 does not");
        check_equal(*row_of(counts).l2_misses.value, 5.0, "only reads");
    }
}

void check_missing_counters() {
    auto count = [](const shared_ptr<FakePerf>& perf) {
        const auto counts = count_one(perf, [&](const Item&) {
            for (size_t event = 0; event < benchmark_detail::kEvents; event++) {
                perf->add(static_cast<Event>(event), 1000);
            }
        });
        check_equal(perf->open_fds.size(), size_t{0}, "closed again");
        check_equal(row_of(counts).seconds > 99e-6, true, "times are shown");
        return counts;
    };
    // The columns with a value, and the lines above the table
    auto summary = [](const benchmark_detail::Counts& counts) {
        const auto& row = row_of(counts);
        string text;
        auto add = [&](const benchmark_detail::Count& value,
                       const string& name) {
            if (value.value) { text += name + ' '; }
        };
        add(row.instructions, "instructions");
        add(row.per_cycle, "cycle");
        add(row.branch_misses, "branch");
        add(row.l1_misses, "L1");
        add(row.l2_misses, "L2");
        add(row.l3_misses, "L3");
        for (const auto& warning : counts.warnings) {
            text += "| " + warning;
        }
        return text;
    };

    auto perf = make_shared<FakePerf>();
    check_equal(summary(count(perf)),
                string("instructions cycle branch L1 L2 L3 "), "everything");

    perf->errors[Event::INSTRUCTIONS] = EACCES;
    perf->level = 4;
    check_equal(summary(count(perf)),
                string("| no counters: not allowed, kernel.perf_event_paranoid "
                       "is 4 and must be 2 or lower"),
                "not allowed by the setting");
    perf->level = 2;
    check_equal(summary(count(perf)),
                string("| no counters: Permission denied"),
                "not allowed by something else");
    perf->level = nullopt;
    perf->errors[Event::INSTRUCTIONS] = EPERM;
    check_equal(summary(count(perf)),
                string("| no counters: Operation not permitted"),
                "unknown setting");
    for (int error : {ENOENT, ENODEV, EOPNOTSUPP}) {
        perf->errors[Event::INSTRUCTIONS] = error;
        check_equal(summary(count(perf)),
                    string("| no counters: this computer has none, for example "
                           "because it is a virtual machine"),
                    "virtual machine");
    }
    const int readings = perf->readings;
    (void)count(perf);
    check_equal(perf->readings, readings, "nothing is read without counters");

    perf = make_shared<FakePerf>();
    perf->is_intel = false;
    check_equal(summary(count(perf)),
                string("instructions cycle branch L1 | L2 misses, L3 misses: "
                       "not supported by this processor"),
                "another processor");
    for (Event event : {Event::L2_READS, Event::L2_WRITES}) {
        perf = make_shared<FakePerf>();
        perf->errors[event] = ENOENT;
        check_equal(summary(count(perf)),
                    string("instructions cycle branch L1 L3 | L2 misses: "
                           "not supported by this processor"),
                    "never half of a sum");
    }
    perf = make_shared<FakePerf>();
    perf->errors[Event::CYCLES] = ENOENT;
    perf->errors[Event::BRANCH_MISSES] = ENOENT;
    check_equal(summary(count(perf)),
                string("instructions L1 L2 L3 | per cycle, branch misses: "
                       "not supported by this processor"),
                "no cycles");

    const string kNotEnough =
        ": not enough free counters, other programs or kernel.nmi_watchdog may "
        "use them";
    const vector<pair<size_t, string>> fitting = {
        {6, "instructions cycle branch L1 L2 L3 "                        },
        {5, "instructions cycle branch L1 L2 | L3 misses"                },
        {4, "instructions cycle branch L1 | L2 misses, L3 misses"        },
        {3, "instructions cycle branch | L1 misses, L2 misses, L3 misses"},
        {2,
         "instructions cycle | branch misses, L1 misses, L2 misses, L3 "
         "misses"                                                        },
    };
    for (const auto& [free, expected] : fitting) {
        perf = make_shared<FakePerf>();
        perf->free_counters = free;
        check_equal(summary(count(perf)),
                    expected + (free < 6 ? kNotEnough : ""),
                    "columns are left out");
        perf = make_shared<FakePerf>();
        perf->unused_counters = free;
        check_equal(summary(count(perf)),
                    expected + (free < 6 ? kNotEnough : ""),
                    "accepted, but it never runs");
    }

    const string partly =
        "| no counts for a: the counters ran only part of the time, for "
        "example because another program uses them";
    perf = make_shared<FakePerf>();
    perf->unused_counters = 0;
    check_equal(summary(count(perf)),
                string("| no counters: all are in use, for example by another "
                       "program"),
                "nothing is free");
    // 0 for the first event, 1 when a set is opened, 11 for its last event
    for (size_t most : {0, 1, 11}) {
        perf = make_shared<FakePerf>();
        perf->most_fds = most;
        check_equal(summary(count(perf)),
                    string("| no counters: Too many open files"),
                    "no file descriptors");
    }
    perf = make_shared<FakePerf>();
    perf->shared_from = 500;
    check_equal(summary(count(perf)), partly, "shared counters");
    perf = make_shared<FakePerf>();
    perf->fails_from = 500;
    check_equal(summary(count(perf)), partly, "reading fails");
}

void check_count_threads() {
    for (int threads : {0, 2}) {
        Benchmark<Item, int> benchmark({.threads = threads}, fake_clock,
                                       make_shared<FakePerf>());
        benchmark.add("a", [](const Item&) { return 0; });
        check_equal(error_of([&] {
                        return benchmark.counters(1, {
                                                         {"items", items}
                        });
                    }),
                    string("invalid: Benchmark: counters() needs .threads = 1, "
                           "because only one thread is counted"),
                    "threads");
    }

    // Runs of 100 us in which other threads work for some us
    for (double others : {4, 6}) {
        auto perf = make_shared<FakePerf>();
        const auto counts = count_one(
            perf, [&](const Item&) { perf->others += others * 1e-6; });
        const string line =
            "a: other threads were busy during its runs, so their work may be "
            "missing in the counts";
        check_equal(counts.warnings,
                    others > 5 ? vector{line} : vector<string>{},
                    "own threads");
    }

    // Only during the runs
    auto perf = make_shared<FakePerf>();
    Benchmark<int, int> builds({}, fake_clock, perf);
    builds.add(
        "a", [&](int) { return perf->others += 1, 0; },
        [&](int&, int) {
            // The end of a thread that was joined before the run
            perf->others += 0.9e-6;
            return work(2), 0;
        });
    const auto counts = builds.counters(1, {
                                               {"n", [&](int n, mt19937&) {
                                                    perf->others += 1;
                                                    return n;
                                                }}
    });
    check_equal(has(counts.text(), "other threads"), false,
                "making and building may use threads");

    const int openmp_before = openmp_threads();
    set_openmp_threads(3);
    const int three = openmp_threads();
    int openmp = 0;
    (void)count_one(make_shared<FakePerf>(),
                    [&](const Item&) { openmp = openmp_threads(); });
    check_equal(openmp, 1, "OpenMP gets one thread");
    check_equal(openmp_threads(), three, "OpenMP is set back");
    set_openmp_threads(openmp_before);

    auto is_invalid = [](auto function, const string& name) {
        check_equal(error_of(function).substr(0, 9), string("invalid: "), name);
    };
    Benchmark<Item, int> benchmark({}, fake_clock, make_shared<FakePerf>());
    is_invalid(
        [&] {
            return benchmark.counters(1, {
                                             {"items", items}
            });
        },
        "no algorithm");
    benchmark.add("a", [](const Item&) { return 0; });
    is_invalid([&] { return benchmark.counters(1, {}); }, "no kind of input");
    is_invalid(
        [&] {
            return benchmark.counters(0, {
                                             {"items", items}
            });
        },
        "size 0");
}

// Asks Linux directly, so that a mistake in the library is not taken for a
// computer without counters
auto has_real_counters() -> bool {
#ifdef __linux__
    perf_event_attr attributes{};
    attributes.size = sizeof(attributes);
    attributes.type = PERF_TYPE_HARDWARE;
    attributes.config = PERF_COUNT_HW_INSTRUCTIONS;
    attributes.exclude_kernel = 1;
    attributes.exclude_hv = 1;
    const long fd = syscall(SYS_perf_event_open, &attributes, 0, -1, -1, 0);
    if (fd < 0) { return false; }
    close(static_cast<int>(fd));
    return true;
#else
    return false;
#endif
}

// Another profiler can disturb one try
template <typename Input, typename Result>
auto real_rows(
    const Benchmark<Input, Result>& benchmark, int n,
    const vector<pair<string, typename Benchmark<Input, Result>::Maker>>&
        makers) -> vector<benchmark_detail::CountRow> {
    string text;
    for (int i = 0; i < 3; i++) {
        const auto counts = benchmark.counters(n, makers);
        vector<benchmark_detail::CountRow> rows;
        bool is_complete = true;
        for (const auto& kind : counts.kinds) {
            for (const auto& row : kind.rows) {
                rows.push_back(row);
                is_complete = is_complete && row.instructions.value;
            }
        }
        if (is_complete) { return rows; }
        text = counts.text();
    }
    check_equal(text, string(), "the real counters work");
    return {};
}

// The counters of this computer, with wide limits. Cache misses depend on the
// other programs, so they are not checked.
void check_real_counters() {
    if (!has_real_counters()) {
        print("Skipped the tests of the real counters, there are none");
        return;
    }
    Benchmark<Numbers, long> benchmark({.target_seconds = 0.005});
    benchmark.add("sum of the large ones", [](const Numbers& nums) {
        long sum = 0;
        for (int num : nums) {
            if (num >= 500'000) {
                sum += num;
                // Without this, there may be no branch
                benchmark_detail::hide(sum);
            }
        }
        return sum;
    });
    const auto small = real_rows(
        benchmark, 1000,
        {
            {"random", random_numbers()},
            {"sorted", sorted_numbers()}
    });
    const auto large = real_rows(benchmark, 10'000,
                                 {
                                     {"random", random_numbers()}
    });
    if (small.empty() || large.empty()) { return; }
    const auto& random = small[0];
    const auto& sorted = small[1];
    const double ratio =
        *large[0].instructions.value / *random.instructions.value;
    check_equal(ratio > 8 && ratio < 12, true, "ten times the instructions");
    if (random.branch_misses.value && sorted.branch_misses.value) {
        check_equal(*random.branch_misses.value > 200, true, "random branches");
        check_equal(*sorted.branch_misses.value < 100, true, "sorted branches");
    }
    if (random.per_cycle.value && sorted.per_cycle.value) {
        check_equal(*random.per_cycle.value < *sorted.per_cycle.value, true,
                    "wrong guesses cost cycles");
    }

    // Nothing but the call is left of an empty function, in every form
    auto number = [](int n, mt19937&) { return n; };
    Benchmark<int> changes({.target_seconds = 0.001});
    changes.add("form 1", [](int&) {});
    Benchmark<int, int> returns({.target_seconds = 0.001});
    returns.add("form 2", [](const int&) { return 0; });
    returns.add(
        "form 3", [](const int&) { return 0; },
        [](int&, const int&) { return 0; });
    auto rows = real_rows(changes, 1,
                          {
                              {"n", number}
    });
    for (const auto& row : real_rows(returns, 1,
                                     {
                                         {"n", number}
    })) {
        rows.push_back(row);
    }
    const double most = benchmark_detail::kIsOptimized ? 15 : 200;
    for (const auto& row : rows) {
        check_equal(*row.instructions.value < most, true, "empty " + row.name);
    }

    Benchmark<int, int> threads({.target_seconds = 0.001});
    threads.add("a", [](const int&) {
        int sum = 0;
        thread([&] { sum = slow_sum(22); }).join();
        return sum;
    });
    const auto counts = threads.counters(1, {
                                                {"n", number}
    });
    check_equal(has(counts.text(), "other threads were busy"), true,
                "a real thread is noticed");

#ifdef __linux__
    ifstream file("/proc/cpuinfo");
    const string info(istreambuf_iterator<char>(file), {});
    benchmark_detail::RealPerf perf;
    check_equal(perf.knows_l3_events(),
                has(info, "GenuineIntel") && has(perf.caches(), "L3"),
                "Intel with an L3 cache");
#endif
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
    check_crossover_benchmark();
    check_threads();
    check_warnings();
    check_errors();
    check_makers();
    check_real_clock();
    check_count_text();
    check_count_table();
    check_long_names();
    check_count_order();
    check_count_inputs();
    check_group_sizes();
    check_count_values();
    check_missing_counters();
    check_count_threads();
    check_real_counters();
}
}  // namespace

auto main() -> int { return run_tests(self_check); }
