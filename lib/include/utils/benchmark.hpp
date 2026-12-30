#pragma once
#include "utils/detail/benchmark_impl.hpp"

#include <algorithm>
#include <functional>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Benchmark: compares algorithms fairly
// -----------------------------------------------------------------------------
// Usage in demo(), and then ./r -f Name for an optimized build:
//     Benchmark<vector<int>> benchmark;
//     benchmark.add("merge", [](auto& arr) { merge_sort(arr); });
//     benchmark.add("std::sort",
//                   [](auto& arr) { sort(arr.begin(), arr.end()); });
//
//     // How the time grows
//     print(benchmark.over_sizes({250, 500, 1000, 2000}, random_numbers));
//     // Who wins on which kind of input
//     print(benchmark.over_inputs(4000, {{"random", random_numbers},
//                                        {"sorted", sorted_numbers}}));
//     // From which size on one is faster than the other
//     print(benchmark.crossover("merge", "std::sort", 8, 2048,
//                               random_numbers));
//     // Why: what the processor did in one run
//     print(benchmark.counters(64, {{"random", random_numbers}}));
//
// There are three forms:
//     // 1. The function changes the input
//     Benchmark<Input> benchmark;
//     benchmark.add(name, function);  // function(Input&)
//
//     // 2. The function returns a result
//     Benchmark<Input, Result> benchmark;
//     benchmark.add(name, function);  // function(const Input&)
//
//     // 3. Something is built first, which is not timed
//     benchmark.add(name, build, function);  // function(built&, const Input&)
//
// - An input comes from a maker, Input(int n, mt19937& generator). For
//   vector<int>: random_numbers, sorted_numbers, reversed_numbers, few_values.
// - All algorithms must give equal results, otherwise the benchmark is an
//   error. If several results are correct:
//       benchmark.same_if([](auto& a, auto& b) { ... });
//   Pointers need it too, because == compares only their addresses.
// - Options, see BenchmarkOptions:
//       Benchmark<Input> benchmark({.max_run = 1, .threads = 0});
//   Without .threads = 0, OpenMP and TBB get one thread.
// - One operation of a few nanoseconds must be repeated in the function.
//
// The columns of counters(), all per run of the function:
//     per cycle      Instructions per clock cycle. Below 1, it mostly waits.
//     branch misses  Wrong guesses at an if or at the end of a loop
//     L1 misses      Lines of 64 bytes brought into the smallest cache
//     L2, L3 misses  Reads and writes that were not in this cache either. After
//                    an L3 miss, the processor needs the main memory.
// - Reading in order shows almost no L2 and L3 misses, even for large arrays:
//   the processor loads the next lines in advance.
// - A copy of a large array (memcpy, vector) can write past the caches. These
//   writes are not counted, so it looks almost free.
// - Up to three cache misses per run can belong to the call itself. So for a
//   tiny operation, such as one lookup, do many of them in one run.
// - ~ means that the value varies a lot, - that it could not be counted. L2 and
//   L3 misses need an Intel processor.
// - The counted inputs were just made, copied or built. If they fit into a
//   cache, reading them costs no misses there. In the timed runs it can.
// - Every algorithm gets other inputs of the same kind, so small differences
//   mean nothing. The counts give a reason for a time, but no proof.
// - Work inside Linux, such as getting new memory, is only in the time. So is
//   the work of other threads.
// - It takes at least ten inputs per algorithm, also if they are slow to make.
// -----------------------------------------------------------------------------
template <typename Input, typename Result = void>
class Benchmark {
    // What is compared: the results, or the changed inputs
    using Out = std::conditional_t<std::is_void_v<Result>, Input, Result>;
    using Algorithm = benchmark_detail::Algorithm<Input, Out>;

  public:

    using Maker = std::function<Input(int, std::mt19937&)>;

    // Only the tests of the library use another clock and other counters
    explicit Benchmark(
        BenchmarkOptions options = {},
        benchmark_detail::Clock clock = benchmark_detail::steady_seconds,
        std::shared_ptr<benchmark_detail::PerfSystem> perf =
            std::make_shared<benchmark_detail::RealPerf>())
        : options_(options), clock_(std::move(clock)), perf_(std::move(perf)) {
        // Written so that NaN is an error too
        if (!(options.target_seconds > 0) || !(options.max_run > 0)) {
            throw std::invalid_argument(
                "Benchmark: target_seconds and max_run must be above 0");
        }
        if (options.threads < 0) {
            throw std::invalid_argument(
                "Benchmark: threads must not be negative");
        }
        if constexpr (benchmark_detail::has_equality<Out>()) {
            same_ = [](const Out& a, const Out& b) -> bool { return a == b; };
        }
    }

    template <typename Function>
    void add(std::string name, Function function) {
        check_name(name);
        if constexpr (std::is_void_v<Result>) {
            constexpr bool kIsValid = std::is_invocable_v<Function&, Input&>;
            // Such a function takes the input by value or as const Input&
            constexpr bool kChangesNothing =
                std::is_invocable_v<Function&, Input>;
            static_assert(kIsValid,
                          "Benchmark: the function must take an Input&");
            static_assert(
                !kChangesNothing,
                "Benchmark: the function must take an Input& and change it. "
                "If it returns a result, write Benchmark<Input, Result>");
            if constexpr (kIsValid && !kChangesNothing) {
                algorithms_.push_back(
                    {std::move(name),
                     benchmark_detail::changing<Input>(function),
                     benchmark_detail::empty_changing()});
            }
        } else {
            constexpr bool kIsValid =
                std::is_invocable_v<Function&, const Input&>;
            static_assert(kIsValid,
                          "Benchmark: the function must take a const Input&");
            if constexpr (kIsValid) {
                using Returned = std::invoke_result_t<Function&, const Input&>;
                constexpr bool kFits = benchmark_detail::kFits<Returned, Out>;
                static_assert(kFits,
                              "Benchmark: the function must return a Result");
                if constexpr (kFits) {
                    algorithms_.push_back(
                        {std::move(name),
                         benchmark_detail::returning<Input, Out>(function),
                         benchmark_detail::empty_returning()});
                }
            }
        }
    }

    template <typename Build, typename Function>
    void add(std::string name, Build build, Function function) {
        static_assert(
            !std::is_void_v<Result>,
            "Benchmark: with a build function, write Benchmark<Input, Result>");
        check_name(name);
        if constexpr (!std::is_void_v<Result>) {
            using Built =
                std::decay_t<std::invoke_result_t<Build&, const Input&>>;
            constexpr bool kIsValid =
                std::is_invocable_v<Function&, Built&, const Input&>;
            static_assert(
                kIsValid,
                "Benchmark: the function must take what was built, and a "
                "const Input&");
            if constexpr (kIsValid) {
                using Returned =
                    std::invoke_result_t<Function&, Built&, const Input&>;
                constexpr bool kFits = benchmark_detail::kFits<Returned, Out>;
                static_assert(kFits,
                              "Benchmark: the function must return a Result");
                if constexpr (kFits) {
                    algorithms_.push_back(
                        {std::move(name),
                         benchmark_detail::building<Input, Out>(build,
                                                                function),
                         benchmark_detail::empty_building()});
                }
            }
        }
    }

    // Says which results count as equal, instead of ==
    void same_if(std::function<bool(const Out&, const Out&)> same) {
        same_ = std::move(same);
    }

    // The time of each algorithm for each size. The sizes must go up.
    [[nodiscard]] auto over_sizes(const std::vector<int>& sizes,
                                  const Maker& maker) const
        -> benchmark_detail::Growth {
        check_ready();
        if (sizes.empty()) {
            throw std::invalid_argument("Benchmark: no size");
        }
        for (size_t i = 0; i < sizes.size(); i++) {
            check_size(sizes[i]);
            if (i > 0 && sizes[i] <= sizes[i - 1]) {
                throw std::invalid_argument("Benchmark: the sizes must go up");
            }
        }

        const benchmark_detail::ThreadLimit limit(options_.threads);
        benchmark_detail::Warnings warnings;
        benchmark_detail::Growth growth{names(), sizes, {}, {}};
        // Once too slow, an algorithm skips all larger sizes
        std::vector<bool> is_too_slow(algorithms_.size());
        for (int n : sizes) {
            const auto rounds = compare(everybody(), n, maker)
                                    .measure(is_too_slow, false, warnings);
            auto& row = growth.seconds.emplace_back(rounds.size());
            for (size_t k = 0; k < rounds.size(); k++) {
                if (rounds[k].empty()) { continue; }
                row[k] = benchmark_detail::median(rounds[k]);
            }
        }
        growth.warnings = warnings.lines();
        return growth;
    }

    // The algorithms from fast to slow, for each kind of input
    [[nodiscard]] auto over_inputs(
        int n, const std::vector<std::pair<std::string, Maker>>& makers) const
        -> benchmark_detail::Ranking {
        check_kinds(n, makers);

        const benchmark_detail::ThreadLimit limit(options_.threads);
        benchmark_detail::Warnings warnings;
        benchmark_detail::Ranking ranking{n, options_.max_run, {}, {}};
        for (const auto& [name, maker] : makers) {
            std::vector<bool> is_too_slow(algorithms_.size());
            const auto rounds = compare(everybody(), n, maker)
                                    .measure(is_too_slow, false, warnings);
            ranking.kinds.push_back(
                {name, benchmark_detail::rank(names(), rounds, options_.seed)});
        }
        ranking.warnings = warnings.lines();
        return ranking;
    }

    // What the processor did in one run of each algorithm, for each kind of
    // input: instructions, wrong guesses at branches, and cache misses. The
    // times are measured first, without counting.
    [[nodiscard]] auto counters(
        int n, const std::vector<std::pair<std::string, Maker>>& makers) const
        -> benchmark_detail::Counts {
        check_kinds(n, makers);
        if (options_.threads != 1) {
            throw std::invalid_argument(
                "Benchmark: counters() needs .threads = 1, because only one "
                "thread "
                "is counted");
        }

        const benchmark_detail::ThreadLimit limit(options_.threads);
        benchmark_detail::Warnings warnings;
        benchmark_detail::Counters counters(*perf_);
        benchmark_detail::Counts counts{
            n, options_.max_run, perf_->caches(), {}, {}};
        for (const auto& [name, maker] : makers) {
            std::vector<bool> is_too_slow(algorithms_.size());
            auto comparison = compare(everybody(), n, maker);
            const auto rounds =
                comparison.measure(is_too_slow, false, warnings);
            auto& kind = counts.kinds.emplace_back();
            kind.name = name;
            for (size_t k = 0; k < rounds.size(); k++) {
                auto& row = kind.rows.emplace_back();
                row.name = algorithms_[k].name;
                if (rounds[k].empty()) { continue; }
                row.seconds = benchmark_detail::median(rounds[k]);
                if (!counters.is_available()) { continue; }
                const auto counted = comparison.count(k, counters, warnings);
                if (counted) { row.set(*counted); }
            }
            // From fast to slow, and at the end those that were too slow
            std::stable_sort(kind.rows.begin(), kind.rows.end(),
                             [](const auto& a, const auto& b) {
                                 if (a.seconds == 0) { return false; }
                                 return b.seconds == 0 || a.seconds < b.seconds;
                             });
        }
        counts.warnings = warnings.lines();
        counts.warnings.insert(counts.warnings.end(),
                               counters.messages().begin(),
                               counters.messages().end());
        return counts;
    }

    // From which size on one of the two is faster. Tests four sizes per
    // doubling from low to high. An algorithm above max_run loses.
    [[nodiscard]] auto crossover(const std::string& a, const std::string& b,
                                 int low, int high, const Maker& maker) const
        -> benchmark_detail::Crossover {
        const std::vector<const Algorithm*> pair = {find(a), find(b)};
        check_size(low);
        if (a == b) {
            throw std::invalid_argument(
                "Benchmark: crossover() needs two algorithms");
        }
        const auto sizes = benchmark_detail::crossover_sizes(low, high);
        if (low >= high || sizes.size() < 3) {
            throw std::invalid_argument(
                "Benchmark: crossover() needs at least three sizes from low to "
                "high");
        }

        const benchmark_detail::ThreadLimit limit(options_.threads);
        benchmark_detail::Warnings warnings;
        std::vector<bool> is_too_slow(2);
        std::vector<int> tested;
        std::string winners;
        for (int n : sizes) {
            const auto rounds =
                compare(pair, n, maker).measure(is_too_slow, true, warnings);
            if (is_too_slow[0] && is_too_slow[1]) { break; }
            tested.push_back(n);
            if (is_too_slow[0] || is_too_slow[1]) {
                winners += is_too_slow[0] ? 'b' : 'a';
                continue;
            }
            const auto factor = benchmark_detail::factor_of(
                rounds[0], rounds[1], options_.seed);
            winners += factor.high < 1 ? 'a' : factor.low > 1 ? 'b' : '.';
        }
        auto result = benchmark_detail::find_crossover(a, b, tested, winners);
        result.warnings = warnings.lines();
        return result;
    }

  private:

    void check_name(const std::string& name) const {
        for (const auto& algorithm : algorithms_) {
            if (algorithm.name == name) {
                throw std::invalid_argument("Benchmark: " + name +
                                            " was already added");
            }
        }
    }

    void check_ready() const {
        if (algorithms_.empty()) {
            throw std::invalid_argument("Benchmark: no algorithm");
        }
    }

    void check_kinds(
        int n, const std::vector<std::pair<std::string, Maker>>& makers) const {
        check_ready();
        check_size(n);
        if (makers.empty()) {
            throw std::invalid_argument("Benchmark: no kind of input");
        }
    }

    static void check_size(int n) {
        if (n < 1) {
            throw std::invalid_argument("Benchmark: n must be above 0");
        }
    }

    [[nodiscard]] auto find(const std::string& name) const -> const Algorithm* {
        for (const auto& algorithm : algorithms_) {
            if (algorithm.name == name) { return &algorithm; }
        }
        throw std::invalid_argument("Benchmark: there is no algorithm " + name);
    }

    [[nodiscard]] auto everybody() const -> std::vector<const Algorithm*> {
        std::vector<const Algorithm*> all;
        for (const auto& algorithm : algorithms_) {
            all.push_back(&algorithm);
        }
        return all;
    }

    [[nodiscard]] auto names() const -> std::vector<std::string> {
        std::vector<std::string> names;
        for (const auto& algorithm : algorithms_) {
            names.push_back(algorithm.name);
        }
        return names;
    }

    [[nodiscard]] auto compare(std::vector<const Algorithm*> algorithms, int n,
                               const Maker& maker) const {
        return benchmark_detail::Comparison<Input, Out>(
            std::move(algorithms), n, maker, same_, options_, clock_);
    }

    BenchmarkOptions options_;
    benchmark_detail::Clock clock_;
    std::shared_ptr<benchmark_detail::PerfSystem> perf_;
    std::vector<Algorithm> algorithms_;
    std::function<bool(const Out&, const Out&)> same_;
};

// Makers for a Benchmark. The first three hold the same numbers in another
// order.
inline auto random_numbers(int n, std::mt19937& generator) -> std::vector<int> {
    std::vector<int> numbers(static_cast<size_t>(n));
    for (int& number : numbers) {
        number = static_cast<int>(generator() % 1'000'000);
    }
    return numbers;
}

inline auto sorted_numbers(int n, std::mt19937& generator) -> std::vector<int> {
    auto numbers = random_numbers(n, generator);
    std::sort(numbers.begin(), numbers.end());
    return numbers;
}

inline auto reversed_numbers(int n,
                             std::mt19937& generator) -> std::vector<int> {
    auto numbers = sorted_numbers(n, generator);
    std::reverse(numbers.begin(), numbers.end());
    return numbers;
}

// Only 10 different numbers
inline auto few_values(int n, std::mt19937& generator) -> std::vector<int> {
    auto numbers = random_numbers(n, generator);
    for (int& number : numbers) {
        number %= 10;
    }
    return numbers;
}
