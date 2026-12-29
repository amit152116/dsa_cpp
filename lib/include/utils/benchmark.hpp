#pragma once
#include "utils/detail/benchmark_impl.hpp"

#include <fmt/color.h>
#include <fmt/core.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <functional>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Benchmark Utility
// -----------------------------------------------------------------------------
// Usage:
//     {
//         Benchmark bench("Prims MST");
//         prims_MST();
//     } // prints "[Benchmark] Prims MST: 12.34 ms"
// -----------------------------------------------------------------------------
class Benchmark {
  public:

    Benchmark(const Benchmark&) = default;
    Benchmark(Benchmark&&) = delete;

    auto operator=(const Benchmark&) -> Benchmark& = default;
    auto operator=(Benchmark&&) -> Benchmark& = delete;

    explicit Benchmark(std::string label, bool log_to_file = false)
        : label_(std::move(label)),
          start_(Clock::now()),
          log_to_file_(log_to_file) {}

    ~Benchmark() {
        std::string log_line =
            fmt::format("[Benchmark] {}: {:.3f} ms", label_, elapsed());

        // Print to console (green)
        fmt::print(fmt::fg(fmt::color::green), "{}\n", log_line);

        // Optional file output
        if (log_to_file_) {
            static std::ofstream log_file("benchmark.log", std::ios::app);
            if (log_file.is_open()) { log_file << log_line << '\n'; }
        }
    }

    [[nodiscard]] auto elapsed() const -> double {
        return std::chrono::duration_cast<
                   std::chrono::duration<double, std::milli>>(Clock::now() -
                                                              start_)
            .count();
    }

  private:

    using Clock = std::chrono::high_resolution_clock;
    std::string label_;
    std::chrono::time_point<Clock> start_;
    bool log_to_file_;
};

// -----------------------------------------------------------------------------
// Race: compares algorithms fairly
// -----------------------------------------------------------------------------
// Usage in demo(), and then ./r -f Name for an optimized build:
//     Race<vector<int>> race;
//     race.add("merge", [](auto& arr) { merge_sort(arr); });
//     race.add("std::sort", [](auto& arr) { sort(arr.begin(), arr.end()); });
//
//     // How the time grows
//     print(race.over_sizes({250, 500, 1000, 2000}, random_numbers));
//     // Who wins on which kind of input
//     print(race.over_inputs(4000, {{"random", random_numbers},
//                                   {"sorted", sorted_numbers}}));
//     // From which size on one is faster than the other
//     print(race.crossover("merge", "std::sort", 8, 2048, random_numbers));
//
// There are three forms:
//     Race<Input> race;          // 1. The function changes the input
//     race.add(name, function);  //    function(Input&)
//
//     Race<Input, Result> race;  // 2. The function returns a result
//     race.add(name, function);  //    function(const Input&)
//
//     // 3. Something is built first, which is not timed
//     race.add(name, build, function);  // function(built&, const Input&)
//
// - An input comes from a maker, Input(int n, mt19937& generator). For
//   vector<int>: random_numbers, sorted_numbers, reversed_numbers, few_values.
// - All algorithms must give equal results, otherwise the race is an error. If
//   several results are correct: race.same_if([](auto& a, auto& b) { ... });
//   Pointers need it too, because == compares only their addresses.
// - Options: Race<Input> race({.max_run = 1, .threads = 0}); see RaceOptions.
//   Without .threads = 0, OpenMP and TBB get one thread.
// - One operation of a few nanoseconds must be repeated in the function.
// -----------------------------------------------------------------------------
template <typename Input, typename Result = void>
class Race {
    // What is compared: the results, or the changed inputs
    using Out = std::conditional_t<std::is_void_v<Result>, Input, Result>;
    using Algorithm = benchmark_detail::Algorithm<Input, Out>;

  public:

    using Maker = std::function<Input(int, std::mt19937&)>;

    // Only the tests of the library use another clock
    explicit Race(
        RaceOptions options = {},
        benchmark_detail::Clock clock = benchmark_detail::steady_seconds)
        : options_(options), clock_(std::move(clock)) {
        // Written so that NaN is an error too
        if (!(options.target_seconds > 0) || !(options.max_run > 0)) {
            throw std::invalid_argument(
                "Race: target_seconds and max_run must be above 0");
        }
        if (options.threads < 0) {
            throw std::invalid_argument("Race: threads must not be negative");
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
            static_assert(kIsValid, "Race: the function must take an Input&");
            static_assert(
                !kChangesNothing,
                "Race: the function must take an Input& and change it. "
                "If it returns a result, write Race<Input, Result>");
            if constexpr (kIsValid && !kChangesNothing) {
                algorithms_.push_back(
                    {std::move(name),
                     benchmark_detail::changing<Input>(function)});
            }
        } else {
            constexpr bool kIsValid =
                std::is_invocable_v<Function&, const Input&>;
            static_assert(kIsValid,
                          "Race: the function must take a const Input&");
            if constexpr (kIsValid) {
                using Returned = std::invoke_result_t<Function&, const Input&>;
                constexpr bool kFits = benchmark_detail::kFits<Returned, Out>;
                static_assert(kFits, "Race: the function must return a Result");
                if constexpr (kFits) {
                    algorithms_.push_back(
                        {std::move(name),
                         benchmark_detail::returning<Input, Out>(function)});
                }
            }
        }
    }

    template <typename Build, typename Function>
    void add(std::string name, Build build, Function function) {
        static_assert(!std::is_void_v<Result>,
                      "Race: with a build function, write Race<Input, Result>");
        check_name(name);
        if constexpr (!std::is_void_v<Result>) {
            using Built =
                std::decay_t<std::invoke_result_t<Build&, const Input&>>;
            constexpr bool kIsValid =
                std::is_invocable_v<Function&, Built&, const Input&>;
            static_assert(kIsValid,
                          "Race: the function must take what was built, and a "
                          "const Input&");
            if constexpr (kIsValid) {
                using Returned =
                    std::invoke_result_t<Function&, Built&, const Input&>;
                constexpr bool kFits = benchmark_detail::kFits<Returned, Out>;
                static_assert(kFits, "Race: the function must return a Result");
                if constexpr (kFits) {
                    algorithms_.push_back(
                        {std::move(name),
                         benchmark_detail::building<Input, Out>(build,
                                                                function)});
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
        if (sizes.empty()) { throw std::invalid_argument("Race: no size"); }
        for (size_t i = 0; i < sizes.size(); i++) {
            check_size(sizes[i]);
            if (i > 0 && sizes[i] <= sizes[i - 1]) {
                throw std::invalid_argument("Race: the sizes must go up");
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
        check_ready();
        check_size(n);
        if (makers.empty()) {
            throw std::invalid_argument("Race: no kind of input");
        }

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

    // From which size on one of the two is faster. Tests four sizes per
    // doubling from low to high. An algorithm above max_run loses.
    [[nodiscard]] auto crossover(const std::string& a, const std::string& b,
                                 int low, int high, const Maker& maker) const
        -> benchmark_detail::Crossover {
        const std::vector<const Algorithm*> pair = {find(a), find(b)};
        check_size(low);
        if (a == b) {
            throw std::invalid_argument(
                "Race: crossover() needs two algorithms");
        }
        const auto sizes = benchmark_detail::crossover_sizes(low, high);
        if (low >= high || sizes.size() < 3) {
            throw std::invalid_argument(
                "Race: crossover() needs at least three sizes from low to "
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
                throw std::invalid_argument("Race: " + name +
                                            " was already added");
            }
        }
    }

    void check_ready() const {
        if (algorithms_.empty()) {
            throw std::invalid_argument("Race: no algorithm");
        }
    }

    static void check_size(int n) {
        if (n < 1) { throw std::invalid_argument("Race: n must be above 0"); }
    }

    [[nodiscard]] auto find(const std::string& name) const -> const Algorithm* {
        for (const auto& algorithm : algorithms_) {
            if (algorithm.name == name) { return &algorithm; }
        }
        throw std::invalid_argument("Race: there is no algorithm " + name);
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

    RaceOptions options_;
    benchmark_detail::Clock clock_;
    std::vector<Algorithm> algorithms_;
    std::function<bool(const Out&, const Out&)> same_;
};

// Makers for a Race. The first three hold the same numbers in another order.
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
