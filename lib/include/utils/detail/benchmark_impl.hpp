#pragma once

#include "utils/detail/perf_impl.hpp"

// Internals of utils/benchmark.hpp: rounds, statistics and tables

#include <fmt/format.h>
#include <tbb/global_control.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <climits>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(_OPENMP) && __has_include(<omp.h>)
#include <omp.h>
#define BENCHMARK_HAS_OPENMP 1
#else
#define BENCHMARK_HAS_OPENMP 0
#endif

// How a Benchmark measures. Times are in seconds.
struct BenchmarkOptions {
    double target_seconds = 0.1;  // aim per algorithm and size, not a limit
    double max_run = 0.1;  // algorithms with slower runs do not take part
    int threads = 1;       // for OpenMP and TBB, 0 leaves them alone
    unsigned seed = 42;
};

namespace benchmark_detail {

constexpr double kGroupSeconds = 20e-6;  // shorter groups are not reliable
constexpr int kWarmUpRuns = 5;
constexpr int kMinPairs = 5;  // pairs of rounds
constexpr int kMaxPairs = 100;
constexpr double kMaxList = 10'000;
constexpr double kPrepareSeconds = 1e-3;  // always allowed for the inputs
constexpr double kShortestTime = 1e-12;   // so that nothing is divided by 0

// For the counters of the processor
constexpr size_t kCountGroups = 10;  // half for reads, half for writes
constexpr int kMostInputs = 32;      // per group
constexpr int kEmptyRuns = 21;       // to measure the cost of counting
// Of other threads per run, always allowed: a thread that was joined still
// needs some time to end
constexpr double kThreadSeconds = 1e-6;
constexpr int kFirstEmptyRuns = 5;                   // thrown away
constexpr int kFirstCountRound = 2 * kMaxPairs + 1;  // after all timed ones

#ifdef __OPTIMIZE__
constexpr bool kIsOptimized = true;
#else
constexpr bool kIsOptimized = false;
#endif

using Clock = std::function<double()>;  // seconds

inline auto steady_seconds() -> double {
    return std::chrono::duration<double>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// The compiler must assume that the value is read and changed here. So it
// cannot remove the work, or calculate the same result only once.
template <typename T>
void hide(const T& value) {
#ifdef __GNUC__
    asm volatile("" : : "r"(std::addressof(value)) : "memory");
#else
    static const volatile void* volatile sink = nullptr;
    sink = std::addressof(value);
#endif
}

// Limits OpenMP and TBB, and sets them back at the end
class ThreadLimit {
  public:

    explicit ThreadLimit(int threads) {
        if (threads == 0) { return; }
        tbb_.emplace(tbb::global_control::max_allowed_parallelism,
                     static_cast<size_t>(threads));
#if BENCHMARK_HAS_OPENMP
        openmp_ = omp_get_max_threads();
        omp_set_num_threads(threads);
#endif
    }

    ~ThreadLimit() {
#if BENCHMARK_HAS_OPENMP
        if (openmp_ > 0) { omp_set_num_threads(openmp_); }
#endif
    }

    ThreadLimit(const ThreadLimit&) = delete;
    ThreadLimit(ThreadLimit&&) = delete;
    auto operator=(const ThreadLimit&) -> ThreadLimit& = delete;
    auto operator=(ThreadLimit&&) -> ThreadLimit& = delete;

  private:

    std::optional<tbb::global_control> tbb_;
    int openmp_ = 0;
};

// ------------------------------------------------------------- Statistics
inline auto median(std::vector<double> values) -> double {
    // Much faster than sorting everything
    const auto middle = values.begin() + std::ssize(values) / 2;
    std::nth_element(values.begin(), middle, values.end());
    if (values.size() % 2 == 1) { return *middle; }
    return (*std::max_element(values.begin(), middle) + *middle) / 2;
}

// How many times slower, with the range where it lies with 95% certainty
struct Factor {
    double median = 1;
    double low = 1;
    double high = 1;
};

// Compares the times of the same rounds. The range comes from drawing the
// rounds again many times (bootstrap).
inline auto factor_of(const std::vector<double>& times,
                      const std::vector<double>& others,
                      unsigned seed) -> Factor {
    std::vector<double> factors(times.size());
    for (size_t i = 0; i < times.size(); i++) {
        factors[i] = times[i] / others[i];
    }

    constexpr int kDraws = 500;
    std::mt19937 generator(seed);
    std::vector<double> medians(kDraws);
    std::vector<double> drawn(factors.size());
    for (double& value : medians) {
        for (double& factor : drawn) {
            factor = factors[generator() % factors.size()];
        }
        value = median(drawn);
    }
    std::sort(medians.begin(), medians.end());
    return {median(factors), medians[kDraws / 40],
            medians[kDraws - 1 - kDraws / 40]};
}

// Slope of the line that fits the points best
inline auto slope(const std::vector<double>& x,
                  const std::vector<double>& y) -> double {
    const auto count = static_cast<double>(x.size());
    const double mean_x = std::accumulate(x.begin(), x.end(), 0.0) / count;
    const double mean_y = std::accumulate(y.begin(), y.end(), 0.0) / count;
    double above = 0;
    double below = 0;
    for (size_t i = 0; i < x.size(); i++) {
        above += (x[i] - mean_x) * (y[i] - mean_y);
        below += (x[i] - mean_x) * (x[i] - mean_x);
    }
    return above / below;
}

// True if the middle half of the rounds differs by more than 20%
inline auto is_shaky(std::vector<double> times) -> bool {
    std::sort(times.begin(), times.end());
    const double middle = times[times.size() * 3 / 4] - times[times.size() / 4];
    return middle > 0.2 * median(times);
}

// ----------------------------------------------------------------- Rounds
// Holds what make() returns, without moving it: the end of a moved object would
// be timed. Also for bool, which has no address in a vector.
template <typename T>
struct Box {
    template <typename Make>
    requires std::invocable<Make&> explicit Box(Make make)
        : value(static_cast<T>(make())) {}

    T value;
};

struct Sample {
    double prepare = 0;  // copying and building
    double run = 0;
};

// Out is what the results are compared by
template <typename Input, typename Out>
struct Algorithm {
    using Inputs = std::vector<const Input*>;
    using Results = std::vector<Box<Out>>;

    std::string name;
    // Runs once per input, and gives the results if they are wanted
    std::function<Sample(const Inputs&, const Clock&, Results*)> run;
    // The same form with a function that does nothing, to measure what the
    // counting costs
    std::function<Sample(const std::vector<const char*>&, const Clock&,
                         std::vector<Box<char>>*)>
        empty;
};

// Form 1: the function changes a copy of the input
template <typename Input, typename Function>
auto changing(Function function) {
    return
        [function](const std::vector<const Input*>& inputs, const Clock& clock,
                   std::vector<Box<Input>>* results) mutable -> Sample {
            const double start = clock();
            std::vector<Box<Input>> copies;
            copies.reserve(inputs.size());
            for (const Input* input : inputs) {
                copies.emplace_back([&]() -> Input { return *input; });
            }
            const double begin = clock();
            for (auto& copy : copies) {
                hide(copy.value);
                if constexpr (std::is_void_v<
                                  std::invoke_result_t<Function&, Input&>>) {
                    function(copy.value);
                } else {
                    // Nobody asked for the result, but it is part of the work
                    const auto& result = function(copy.value);
                    hide(result);
                }
                hide(copy.value);
            }
            const double end = clock();
            if (results != nullptr) { *results = std::move(copies); }
            return {begin - start, end - begin};
        };
}

// Form 2: the function reads the input and returns a result
template <typename Input, typename Out, typename Function>
auto returning(Function function) {
    return
        [function](const std::vector<const Input*>& inputs, const Clock& clock,
                   std::vector<Box<Out>>* results) mutable -> Sample {
            std::vector<Box<Out>> found;
            found.reserve(inputs.size());
            const double begin = clock();
            for (const Input* input : inputs) {
                hide(*input);
                found.emplace_back(
                    [&]() -> decltype(auto) { return function(*input); });
                hide(found.back().value);
            }
            const double end = clock();
            if (results != nullptr) { *results = std::move(found); }
            return {0, end - begin};
        };
}

// Form 3: the function gets what build(input) returned, and the input
template <typename Input, typename Out, typename Build, typename Function>
auto building(Build build, Function function) {
    return [build, function](const std::vector<const Input*>& inputs,
                             const Clock& clock,
                             std::vector<Box<Out>>* results) mutable -> Sample {
        using Built = std::decay_t<std::invoke_result_t<Build&, const Input&>>;
        const double start = clock();
        std::vector<Box<Built>> built;
        std::vector<Box<Out>> found;
        built.reserve(inputs.size());
        found.reserve(inputs.size());
        for (const Input* input : inputs) {
            built.emplace_back(
                [&]() -> decltype(auto) { return build(*input); });
        }
        const double begin = clock();
        for (size_t i = 0; i < inputs.size(); i++) {
            hide(built[i].value);
            found.emplace_back([&]() -> decltype(auto) {
                return function(built[i].value, *inputs[i]);
            });
            hide(found.back().value);
        }
        const double end = clock();
        if (results != nullptr) { *results = std::move(found); }
        return {begin - start, end - begin};
    };
}

// The three forms with a function that does nothing
inline auto empty_changing() {
    return changing<char>([](char& /*nothing*/) {});
}

inline auto empty_returning() {
    return returning<char, char>([](const char& /*nothing*/) { return '0'; });
}

inline auto empty_building() {
    return building<char, char>(
        [](const char& /*nothing*/) { return '0'; },
        [](char& /*built*/, const char& /*nothing*/) { return '0'; });
}

template <typename T>
concept TupleLike = requires {
    std::tuple_size<T>::value;
};

// std::equality_comparable is also true for a vector or a tuple of a type
// without ==, so this checks the parts too
template <typename T>
consteval auto has_equality() -> bool {
    if constexpr (std::ranges::range<T>) {
        using Value = std::ranges::range_value_t<T>;
        if constexpr (!std::same_as<Value, T>) {
            if (!has_equality<Value>()) { return false; }
        }
    } else if constexpr (TupleLike<T>) {
        return []<size_t... I>(std::index_sequence<I...>) {
            return (has_equality<
                        std::remove_cvref_t<std::tuple_element_t<I, T>>>() &&
                    ...);
        }(std::make_index_sequence<std::tuple_size_v<T>>());
    }
    return std::equality_comparable<T>;
}

// True if a function that returns From fits a Benchmark with the Result To.
// Without this, 1.2 and 1.9 would both become 1 and count as equal.
template <typename From, typename To>
constexpr bool kFits = std::is_convertible_v<From, To> &&
                       !(std::is_floating_point_v<std::remove_cvref_t<From>> &&
                         std::is_integral_v<To>);

// Seconds per run for each algorithm and pair of rounds. Empty for an algorithm
// that did not take part.
using Rounds = std::vector<std::vector<double>>;

// How many times `cost` fits into `limit`, at least once
inline auto fits(double limit, double cost) -> double {
    return std::max(1.0,
                    std::floor(limit / std::max(cost, kShortestTime) + 1e-6));
}

// How many runs are needed for one group
inline auto runs_needed(double seconds) -> double {
    return std::max(
        1.0,
        std::ceil(kGroupSeconds / std::max(seconds, kShortestTime) - 1e-6));
}

// Collects the warnings of a benchmark, with the names of the algorithms
class Warnings {
  public:

    void add_shaky(const std::string& name) { add(shaky_, name); }

    void add_repeated(const std::string& name) { add(repeated_, name); }

    void add_uncounted(const std::string& name) { add(uncounted_, name); }

    void add_threads(const std::string& name) { add(threads_, name); }

    [[nodiscard]] auto lines() const -> std::vector<std::string> {
        std::vector<std::string> lines;
        if (!kIsOptimized) { lines.emplace_back("not optimized, use ./r -f"); }
        if (!shaky_.empty()) {
            lines.push_back(shaky_ +
                            ": times differ by more than 20% between rounds: "
                            "other programs, or inputs that are not equally "
                            "hard");
        }
        if (!repeated_.empty()) {
            lines.push_back(
                repeated_ +
                ": very short runs that repeat the same few inputs, "
                "so they look too fast: do more in one run, such as "
                "n lookups");
        }
        if (!uncounted_.empty()) {
            lines.push_back("no counts for " + uncounted_ +
                            ": the counters ran only part of the time, for "
                            "example because another program uses them");
        }
        if (!threads_.empty()) {
            lines.push_back(threads_ +
                            ": other threads were busy during its runs, so "
                            "their work may be missing in the counts");
        }
        return lines;
    }

  private:

    // Adds each name once
    void add(std::string& names, const std::string& name) {
        if (!known_.insert({&names, name}).second) { return; }
        names += (names.empty() ? "" : ", ") + name;
    }

    std::string shaky_;
    std::string repeated_;
    std::string uncounted_;
    std::string threads_;
    std::set<std::pair<const std::string*, std::string>> known_;
};

// What the counters found for one algorithm. The values are per run, and what
// the counting itself costs is subtracted, so they can be a bit below 0.
struct Counted {
    // For each event, the means of the groups that counted it
    std::array<std::vector<double>, kEvents> groups;
    double cost_cycles = 0;  // of the counting, per run
};

// What a run costs that does nothing, for one set of counters
template <typename Empty>
auto cost_of_counting(const Empty& empty, Counters& counters,
                      size_t set) -> std::optional<Counters::Values> {
    const Clock read = [&counters] { return counters.read(), 0.0; };
    const char input = '0';
    std::array<std::vector<double>, kEvents> found;
    bool is_complete = true;
    counters.start(set);
    for (int i = 0; i < kFirstEmptyRuns + kEmptyRuns; i++) {
        empty({&input}, read, nullptr);
        const auto values = counters.last();
        is_complete = is_complete && values;
        if (!values || i < kFirstEmptyRuns) { continue; }
        for (size_t event = 0; event < kEvents; event++) {
            found[event].push_back((*values)[event]);
        }
    }
    counters.stop();
    if (!is_complete) { return std::nullopt; }
    Counters::Values cost{};
    for (size_t event = 0; event < kEvents; event++) {
        cost[event] = median(found[event]);
    }
    return cost;
}

// One size and one kind of input
template <typename Input, typename Out>
class Comparison {
  public:

    using Entry = Algorithm<Input, Out>;
    using Maker = std::function<Input(int, std::mt19937&)>;
    using Same = std::function<bool(const Out&, const Out&)>;

    Comparison(std::vector<const Entry*> algorithms, int n, const Maker& maker,
               const Same& same, const BenchmarkOptions& options,
               const Clock& clock)
        : algorithms_(std::move(algorithms)),
          n_(n),
          maker_(maker),
          same_(same),
          options_(options),
          clock_(clock) {}

    // Sets is_too_slow for algorithms above max_run, and skips those where it
    // is already set. With needs_two, a single one that is left is not
    // measured.
    auto measure(std::vector<bool>& is_too_slow, bool needs_two,
                 Warnings& warnings) -> Rounds {
        warm_up(is_too_slow);
        std::vector<size_t> order;
        for (size_t i = 0; i < algorithms_.size(); i++) {
            if (!is_too_slow[i]) { order.push_back(i); }
        }
        Rounds rounds(algorithms_.size());
        if (order.empty() || (needs_two && order.size() < 2)) { return rounds; }

        choose_lengths(order);
        std::seed_seq seeds{options_.seed, static_cast<unsigned>(n_)};
        std::mt19937 generator(seeds);
        const double budget =
            options_.target_seconds * static_cast<double>(order.size());
        const double start = clock_();
        for (int pair = 0; pair < kMaxPairs; pair++) {
            if (pair >= kMinPairs && clock_() - start > budget * (1 - 1e-6)) {
                break;
            }
            // Whoever runs later in a round can be much faster, because the
            // processor and the memory are ready for the same input. So the
            // second round has the reverse order, and both give one time.
            std::shuffle(order.begin(), order.end(), generator);
            const auto first = run_round(2 * pair + 1, order);
            std::reverse(order.begin(), order.end());
            const auto second = run_round(2 * pair + 2, order);
            for (size_t k : order) {
                rounds[k].push_back(std::sqrt(first[k] * second[k]));
            }
        }
        for (size_t k : order) {
            const auto& name = algorithms_[k]->name;
            if (is_shaky(rounds[k])) { warnings.add_shaky(name); }
            if (runs_[k] >= 2 * length_) { warnings.add_repeated(name); }
        }
        return rounds;
    }

    // Counts what algorithm k does, after measure(). Every run is counted
    // alone, on an input that was just made. In a list, the inputs would push
    // each other out of the cache.
    auto count(size_t k, Counters& counters,
               Warnings& warnings) const -> std::optional<Counted> {
        const Entry& algorithm = *algorithms_[k];
        const double cost = make_ + prepare_[k] + seconds_[k];
        int size = kMostInputs;
        while (size > 1 && size > fits(options_.target_seconds, cost)) {
            size /= 2;
        }

        Counted counted;
        std::array<Counters::Values, 2> costs{};
        for (size_t set : {0, 1}) {
            const auto found = cost_of_counting(algorithm.empty, counters, set);
            if (!found) {
                warnings.add_uncounted(algorithm.name);
                return std::nullopt;
            }
            costs[set] = *found;
            counted.cost_cycles =
                std::max(counted.cost_cycles,
                         costs[set][static_cast<size_t>(Event::CYCLES)]);
        }

        const Clock read = [&counters] { return counters.read(), 0.0; };
        double others = 0;
        for (size_t group = 0; group < kCountGroups; group++) {
            const size_t set = group % 2;
            // Own inputs for each algorithm: the processor remembers the
            // branches of the one before
            const int round =
                kFirstCountRound + static_cast<int>(k * kCountGroups + group);
            Counters::Values sums{};
            counters.start(set);
            for (int place = 0; place < size; place++) {
                const Input input = make_input(round, place);
                algorithm.run({std::addressof(input)}, read, nullptr);
                const auto values = counters.last();
                if (!values) {
                    counters.stop();
                    warnings.add_uncounted(algorithm.name);
                    return std::nullopt;
                }
                others += counters.last_other_threads();
                for (size_t event = 0; event < kEvents; event++) {
                    sums[event] += (*values)[event] - costs[set][event];
                }
            }
            counters.stop();
            for (size_t event = 0; event < kEvents; event++) {
                if (!counters.has(set, static_cast<Event>(event))) { continue; }
                counted.groups[event].push_back(sums[event] / size);
            }
        }
        const double runs = size * static_cast<double>(kCountGroups);
        if (others > runs * std::max(0.05 * seconds_[k], kThreadSeconds)) {
            warnings.add_threads(algorithm.name);
        }
        return counted;
    }

  private:

    // Every input has its own generator, so it depends neither on the number of
    // rounds nor on the length of the list
    auto make_input(int round, int place) const -> Input {
        std::seed_seq seeds{options_.seed, static_cast<unsigned>(n_),
                            static_cast<unsigned>(round),
                            static_cast<unsigned>(place)};
        std::mt19937 generator(seeds);
        return maker_(n_, generator);
    }

    void warm_up(std::vector<bool>& is_too_slow) {
        seconds_.assign(algorithms_.size(), INFINITY);
        prepare_.assign(algorithms_.size(), INFINITY);
        make_ = INFINITY;
        for (int i = 0; i < kWarmUpRuns; i++) {
            const double start = clock_();
            const Input input = make_input(0, i);
            make_ = std::min(make_, clock_() - start);

            typename Entry::Results first;
            std::string first_name;
            for (size_t k = 0; k < algorithms_.size(); k++) {
                if (is_too_slow[k]) { continue; }
                typename Entry::Results results;
                const Sample sample =
                    algorithms_[k]->run({&input}, clock_, &results);
                if (first.empty()) {
                    first = std::move(results);
                    first_name = algorithms_[k]->name;
                } else {
                    compare(first, first_name, results, algorithms_[k]->name);
                }
                if (sample.run > options_.max_run) { is_too_slow[k] = true; }
                prepare_[k] = std::min(prepare_[k], sample.prepare);
                // The first run is often slower
                if (i > 0) { seconds_[k] = std::min(seconds_[k], sample.run); }
            }
        }
    }

    void compare(const typename Entry::Results& first,
                 const std::string& first_name,
                 const typename Entry::Results& other,
                 const std::string& other_name) const {
        if (!same_) {
            throw std::logic_error(
                "Benchmark: the results have no ==, so say with same_if() "
                "which "
                "ones "
                "are equal");
        }
        if (!same_(first[0].value, other[0].value)) {
            throw std::logic_error(fmt::format(
                "Benchmark: {} and {} give different results for n = {}",
                first_name, other_name, n_));
        }
    }

    // The list is long enough for the fastest algorithm. A slow one runs only
    // the first part of it. Only if making the inputs takes too long, the list
    // is shorter and fast algorithms repeat it.
    void choose_lengths(const std::vector<size_t>& order) {
        double fastest = INFINITY;
        double prepare = make_;
        for (size_t k : order) {
            fastest = std::min(fastest, seconds_[k]);
            prepare += prepare_[k];
        }
        const double limit = options_.target_seconds / 10;
        const double prepare_limit = std::max(limit, kPrepareSeconds);
        const double length = std::min(std::min(runs_needed(fastest), kMaxList),
                                       fits(prepare_limit, prepare));
        length_ = static_cast<int>(length);

        runs_.assign(algorithms_.size(), 1);
        for (size_t k : order) {
            const double needed = runs_needed(seconds_[k]);
            double runs = std::max(needed, fits(limit, seconds_[k]));
            if (needed <= length) {
                runs = std::min(runs, length);
            } else {
                // The copies of one group exist at the same time
                const double most =
                    std::min(fits(prepare_limit, prepare_[k] * length),
                             fits(kMaxList, length));
                runs = length * std::min(std::ceil(needed / length), most);
            }
            runs_[k] = static_cast<int>(runs);
        }
    }

    // Seconds per run for each algorithm
    auto run_round(int round, const std::vector<size_t>& order) const
        -> std::vector<double> {
        std::vector<Box<Input>> list;
        list.reserve(static_cast<size_t>(length_));
        for (int place = 0; place < length_; place++) {
            list.emplace_back([&] { return make_input(round, place); });
        }
        std::vector<double> seconds(algorithms_.size());
        for (size_t k : order) {
            typename Entry::Inputs inputs;
            for (int i = 0; i < runs_[k]; i++) {
                const auto place = static_cast<size_t>(i % length_);
                inputs.push_back(std::addressof(list[place].value));
            }
            const double run = algorithms_[k]->run(inputs, clock_, nullptr).run;
            seconds[k] = std::max(run / runs_[k], kShortestTime);
        }
        return seconds;
    }

    std::vector<const Entry*> algorithms_;
    int n_;
    const Maker& maker_;
    const Same& same_;
    const BenchmarkOptions& options_;
    const Clock& clock_;

    // From the warm-up, in seconds per run
    std::vector<double> seconds_;
    std::vector<double> prepare_;
    double make_ = 0;

    int length_ = 1;         // different inputs per round
    std::vector<int> runs_;  // per round, for each algorithm
};

// ----------------------------------------------------------------- Tables
inline auto time_text(double seconds) -> std::string {
    if (seconds < 10e-9) { return fmt::format("{:.1f} ns", seconds * 1e9); }
    if (seconds < 1e-6) { return fmt::format("{:.0f} ns", seconds * 1e9); }
    if (seconds < 1e-3) { return fmt::format("{:.1f} us", seconds * 1e6); }
    if (seconds < 1) { return fmt::format("{:.1f} ms", seconds * 1e3); }
    return fmt::format("{:.2f} s", seconds);
}

inline auto factor_text(double factor) -> std::string {
    if (factor < 9.995) { return fmt::format("{:.2f}", factor); }
    if (factor < 99.95) { return fmt::format("{:.1f}", factor); }
    return fmt::format("{:.0f}", factor);
}

inline auto lines_of(const std::vector<std::string>& warnings) -> std::string {
    std::string text;
    for (const auto& warning : warnings) {
        text += warning + '\n';
    }
    return text;
}

// ----------------------------------------------------------------- Growth
struct Growth {
    std::vector<std::string> names;
    std::vector<int> sizes;
    // [size][algorithm], empty if the algorithm was too slow
    std::vector<std::vector<std::optional<double>>> seconds;
    std::vector<std::string> warnings;

    [[nodiscard]] auto text() const -> std::string {
        std::vector<size_t> widths;
        std::string text = fmt::format("{:>{}}", "n", number_width());
        for (const auto& name : names) {
            widths.push_back(std::max<size_t>(18, name.size() + 2));
            text += fmt::format("{:>{}}", name, widths.back());
        }
        text += '\n';
        for (size_t row = 0; row < sizes.size(); row++) {
            text += row_text(row, widths);
        }
        text += slopes_text(widths);
        if (is_doubling()) {
            text +=
                "\nWhen n doubles: x2 is n, a bit more than x2 is n log n, x4 "
                "is "
                "n^2.\n";
        }
        return lines_of(warnings) + text;
    }

  private:

    [[nodiscard]] auto row_text(
        size_t row, const std::vector<size_t>& widths) const -> std::string {
        constexpr size_t kFactorWidth = 7;
        std::string text = fmt::format("{:>{}}", sizes[row], number_width());
        for (size_t k = 0; k < names.size(); k++) {
            const auto& time = seconds[row][k];
            std::string factor;
            if (time && row > 0 && seconds[row - 1][k]) {
                const double times = *time / *seconds[row - 1][k];
                factor = fmt::format("x{:.{}f}", times, times < 100 ? 1 : 0);
            }
            text += fmt::format("{:>{}}{:>{}}", time ? time_text(*time) : "-",
                                widths[k] - kFactorWidth, factor, kFactorWidth);
        }
        text.erase(text.find_last_not_of(' ') + 1);
        return text + '\n';
    }

    // Of the column n
    [[nodiscard]] auto number_width() const -> size_t {
        return std::max<size_t>(6, std::to_string(sizes.back()).size() + 1);
    }

    // The slopes on logarithmic scales, or the factor per step of 1 if the
    // sizes are close to each other
    [[nodiscard]] auto slopes_text(const std::vector<size_t>& widths) const
        -> std::string {
        const bool is_close = sizes.back() / 2.0 < sizes.front();
        bool has_slope = false;
        std::string text = fmt::format("{:<{}}", "grows", number_width());
        for (size_t k = 0; k < names.size(); k++) {
            std::vector<double> x;
            std::vector<double> y;
            for (size_t row = 0; row < sizes.size(); row++) {
                if (!seconds[row][k]) { continue; }
                const double n = sizes[row];
                x.push_back(is_close ? n : std::log(n));
                y.push_back(std::log(*seconds[row][k]));
            }
            std::string cell = "-";
            if (x.size() >= 3) {
                has_slope = true;
                const double rate = slope(x, y);
                cell = is_close ? fmt::format("x{:.2f} per n", std::exp(rate))
                                : fmt::format("n^{:.2f}", rate);
            }
            text += fmt::format("{:>{}}", cell, widths[k]);
        }
        return has_slope ? text + '\n' : "";
    }

    [[nodiscard]] auto is_doubling() const -> bool {
        for (size_t i = 1; i < sizes.size(); i++) {
            if (sizes[i] / 2.0 != sizes[i - 1]) { return false; }
        }
        return sizes.size() > 1;
    }
};

// ---------------------------------------------------------------- Ranking
struct RankingEntry {
    std::string name;
    int place = 0;  // 0 if the algorithm was too slow
    double seconds = 0;
    Factor factor;        // against the fastest
    std::string same_as;  // the first algorithm of the same place
    bool is_often_faster =
        false;  // than same_as, although its median is larger
};

// Fastest first. An algorithm without a clear difference to the first one of
// the place above shares that place.
inline auto rank(const std::vector<std::string>& names, const Rounds& rounds,
                 unsigned seed) -> std::vector<RankingEntry> {
    std::vector<size_t> order;
    std::vector<double> medians(names.size());
    for (size_t k = 0; k < names.size(); k++) {
        if (rounds[k].empty()) { continue; }
        medians[k] = median(rounds[k]);
        order.push_back(k);
    }
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        return medians[a] < medians[b];
    });

    std::vector<RankingEntry> entries;
    size_t head = 0;  // the first one of the current place
    int place = 1;
    for (size_t i = 0; i < order.size(); i++) {
        const size_t k = order[i];
        RankingEntry entry{names[k], 1, medians[k], {}, "", false};
        if (i > 0) {
            entry.factor = factor_of(rounds[k], rounds[order[0]], seed);
            const Factor to_head =
                factor_of(rounds[k], rounds[order[head]], seed);
            if (to_head.low > 1) {
                head = i;
                place = static_cast<int>(i) + 1;
            } else {
                entry.same_as = names[order[head]];
                entry.is_often_faster = to_head.high < 1;
            }
        }
        entry.place = place;
        entries.push_back(entry);
    }
    for (size_t k = 0; k < names.size(); k++) {
        if (rounds[k].empty()) {
            entries.push_back({names[k], 0, 0, {}, "", false});
        }
    }
    return entries;
}

struct Ranking {
    struct Kind {
        std::string name;
        std::vector<RankingEntry> entries;
    };

    int n = 0;
    double max_run = 0;
    std::vector<Kind> kinds;
    std::vector<std::string> warnings;

    [[nodiscard]] auto text() const -> std::string {
        std::string text = lines_of(warnings);
        for (size_t i = 0; i < kinds.size(); i++) {
            text += fmt::format("{}{}, n = {}\n", i > 0 ? "\n" : "",
                                kinds[i].name, n);
            size_t width = 12;
            for (const auto& entry : kinds[i].entries) {
                width = std::max(width, entry.name.size() + 1);
            }
            for (size_t row = 0; row < kinds[i].entries.size(); row++) {
                text += entry_text(kinds[i].entries[row], width, row == 0);
            }
        }
        return text;
    }

  private:

    [[nodiscard]] auto entry_text(const RankingEntry& entry, size_t width,
                                  bool is_first) const -> std::string {
        if (entry.place == 0) {
            return fmt::format(
                "  -  {:<{}}not measured, one run takes longer than {} s\n",
                entry.name, width, max_run);
        }
        std::string text =
            fmt::format("  {}. {:<{}}{:>10}", entry.place, entry.name, width,
                        time_text(entry.seconds));
        if (!is_first) {
            text += fmt::format(
                "   x{:<6} ({} to {})", factor_text(entry.factor.median),
                factor_text(entry.factor.low), factor_text(entry.factor.high));
        }
        if (!entry.same_as.empty()) {
            text += entry.is_often_faster
                      ? "   faster than " + entry.same_as + " in most rounds"
                      : "   no clear difference to " + entry.same_as;
        }
        return text + '\n';
    }
};

// ----------------------------------------------------------------- Counts
struct Count {
    std::optional<double> value;  // empty if it could not be counted
    bool is_shaky = false;
};

// The median of the groups. It is shaky if the middle half of them is wider
// than a quarter of the median, and also wider than min_spread.
inline auto count_of(std::vector<double> groups, double min_spread) -> Count {
    if (groups.empty()) { return {}; }
    std::sort(groups.begin(), groups.end());
    const double middle =
        groups[groups.size() * 3 / 4] - groups[groups.size() / 4];
    const double value = std::max(0.0, median(groups));
    return {value, middle > min_spread && middle > value / 4};
}

inline auto count_text(const Count& count) -> std::string {
    if (!count.value) { return "-"; }
    const std::string sign = count.is_shaky ? "~" : "";
    double value = *count.value;
    if (value == 0) { return sign + "0"; }
    if (value < 0.1) { return sign + "<0.1"; }
    if (value < 9.95) { return sign + fmt::format("{:.1f}", value); }
    if (value < 999.5) { return sign + fmt::format("{:.0f}", value); }
    std::string unit;
    for (const char* next : {"k", "M", "G"}) {
        if (value < 999.5) { break; }
        value /= 1000;
        unit = next;
    }
    const int digits = value < 9.995 ? 2 : value < 99.95 ? 1 : 0;
    return sign + fmt::format("{:.{}f}{}", value, digits, unit);
}

struct CountRow {
    std::string name;
    double seconds = 0;  // 0 if the algorithm was too slow
    Count instructions;
    Count per_cycle;
    Count branch_misses;
    Count l1_misses;
    Count l2_misses;
    Count l3_misses;

    void set(const Counted& counted) {
        auto groups = [&](Event event) -> const std::vector<double>& {
            return counted.groups[static_cast<size_t>(event)];
        };
        // Reads and writes are different groups, so their medians are added
        auto sum = [&](Event reads, Event writes) -> Count {
            const Count a = count_of(groups(reads), 1);
            const Count b = count_of(groups(writes), 1);
            if (!a.value || !b.value) { return {}; }
            return {*a.value + *b.value, a.is_shaky || b.is_shaky};
        };
        instructions = count_of(groups(Event::INSTRUCTIONS), 1);
        branch_misses = count_of(groups(Event::BRANCH_MISSES), 1);
        l1_misses = count_of(groups(Event::L1_MISSES), 1);
        l2_misses = sum(Event::L2_READS, Event::L2_WRITES);
        l3_misses = sum(Event::L3_READS, Event::L3_WRITES);

        const auto& cycles = groups(Event::CYCLES);
        if (cycles.empty() || median(cycles) <= 0) { return; }
        std::vector<double> ratios;
        for (size_t i = 0; i < cycles.size(); i++) {
            if (cycles[i] <= 0) { continue; }
            ratios.push_back(groups(Event::INSTRUCTIONS)[i] / cycles[i]);
        }
        // Far below the cost of counting, the ratio means nothing
        if (median(cycles) < counted.cost_cycles / 2) { return; }
        per_cycle = count_of(ratios, 0);
        if (median(cycles) < counted.cost_cycles) { per_cycle.is_shaky = true; }
    }
};

struct Counts {
    struct Kind {
        std::string name;
        std::vector<CountRow> rows;
    };

    int n = 0;
    double max_run = 0;
    std::string caches;
    std::vector<Kind> kinds;
    std::vector<std::string> warnings;

    [[nodiscard]] auto text() const -> std::string {
        std::string text = lines_of(warnings);
        text += fmt::format("Counters per run, n = {}\n", n);
        if (!caches.empty()) { text += "Caches: " + caches + '\n'; }
        bool has_shaky = false;
        for (const Kind& kind : kinds) {
            size_t width = 12;
            for (const auto& row : kind.rows) {
                width = std::max(width, row.name.size() + 1);
            }
            width = std::max(width, kind.name.size());
            text += fmt::format("\n{:<{}}{:>11}", kind.name, width, "time");
            for (const Field& field : kFields) {
                text += std::string("  ") + field.name;
            }
            text += '\n';
            for (const auto& row : kind.rows) {
                text += row_text(row, width);
                for (const Field& field : kFields) {
                    has_shaky = has_shaky || (row.*field.count).is_shaky;
                }
            }
        }
        if (has_shaky) { text += "\n~ varies a lot between groups of runs\n"; }
        return text;
    }

  private:

    struct Field {
        const char* name;
        Count CountRow::*count;
    };

    static constexpr std::array<Field, 6> kFields = {
        {{"instructions", &CountRow::instructions},
         {"per cycle", &CountRow::per_cycle},
         {"branch misses", &CountRow::branch_misses},
         {"L1 misses", &CountRow::l1_misses},
         {"L2 misses", &CountRow::l2_misses},
         {"L3 misses", &CountRow::l3_misses}}
    };

    [[nodiscard]] auto row_text(const CountRow& row,
                                size_t width) const -> std::string {
        if (row.seconds == 0) {
            return fmt::format(
                "{:<{}}not measured, one run takes longer than {} s\n",
                row.name, width, max_run);
        }
        std::string text = fmt::format("{:<{}}{:>11}", row.name, width,
                                       time_text(row.seconds));
        for (const Field& field : kFields) {
            text += fmt::format("  {:>{}}", count_text(row.*field.count),
                                std::string_view(field.name).size());
        }
        return text + '\n';
    }
};

// -------------------------------------------------------------- Crossover
struct Crossover {
    std::string winner;  // empty if there is no clear one at the largest sizes
    std::string loser;
    int from = 0;          // the winner wins every tested size from here on
    int loser_up_to = 0;   // largest size that the loser won, 0 if none
    bool changes = false;  // the winner also won a size below loser_up_to
    int first = 0;         // the tested sizes, 0 if there are none
    int last = 0;
    std::vector<std::string> warnings;

    [[nodiscard]] auto text() const -> std::string {
        std::string text = lines_of(warnings);
        if (last == 0) { return text + "both are too slow at every size\n"; }
        if (winner.empty()) {
            text += "no clear winner at the largest sizes";
        } else if (from == first) {
            text += winner + " is faster at all sizes";
        } else {
            text += fmt::format("{} is faster from n = {} on, ", winner, from);
            text += loser_up_to == 0
                      ? "below that it is unclear"
                      : fmt::format("{} up to n = {}", loser, loser_up_to);
            if (changes) {
                text += ", the winner changes more than once below that";
            }
        }
        return text + fmt::format(" (tested {} to {})\n", first, last);
    }
};

// Four sizes per doubling. They never depend on measured times.
inline auto crossover_sizes(int low, int high) -> std::vector<int> {
    std::vector<int> sizes;
    for (int k = 0;; k++) {
        const double size = std::round(low * std::pow(2.0, k / 4.0));
        if (size >= high) { break; }
        const int n = static_cast<int>(size);
        if (sizes.empty() || n > sizes.back()) { sizes.push_back(n); }
    }
    sizes.push_back(high);
    return sizes;
}

// winners has one letter per size: 'a', 'b', or '.' if it is unclear
inline auto find_crossover(const std::string& a, const std::string& b,
                           const std::vector<int>& sizes,
                           const std::string& winners) -> Crossover {
    Crossover result;
    if (sizes.empty()) { return result; }
    result.first = sizes.front();
    result.last = sizes.back();

    // One size alone could be luck, so the last three must agree
    const size_t count = winners.size();
    const char best = winners.back();
    if (count < 3 || best == '.' || winners[count - 2] != best ||
        winners[count - 3] != best) {
        return result;
    }
    result.winner = best == 'a' ? a : b;
    result.loser = best == 'a' ? b : a;

    size_t start = count - 1;
    while (start > 0 && winners[start - 1] == best) {
        start--;
    }
    result.from = sizes[start];
    for (size_t i = start; i-- > 0;) {
        if (winners[i] == '.') { continue; }
        if (winners[i] != best) {
            if (result.loser_up_to == 0) { result.loser_up_to = sizes[i]; }
        } else if (result.loser_up_to != 0) {
            result.changes = true;
        }
    }
    return result;
}

}  // namespace benchmark_detail

// So that print() and fmt work with the results
template <>
struct fmt::formatter<benchmark_detail::Growth>
    : fmt::formatter<std::string_view> {
    template <typename Context>
    auto format(const benchmark_detail::Growth& growth,
                Context& context) const {
        return fmt::formatter<std::string_view>::format(growth.text(), context);
    }
};

template <>
struct fmt::formatter<benchmark_detail::Ranking>
    : fmt::formatter<std::string_view> {
    template <typename Context>
    auto format(const benchmark_detail::Ranking& ranking,
                Context& context) const {
        return fmt::formatter<std::string_view>::format(ranking.text(),
                                                        context);
    }
};

template <>
struct fmt::formatter<benchmark_detail::Counts>
    : fmt::formatter<std::string_view> {
    template <typename Context>
    auto format(const benchmark_detail::Counts& counts,
                Context& context) const {
        return fmt::formatter<std::string_view>::format(counts.text(), context);
    }
};

template <>
struct fmt::formatter<benchmark_detail::Crossover>
    : fmt::formatter<std::string_view> {
    template <typename Context>
    auto format(const benchmark_detail::Crossover& crossover,
                Context& context) const {
        return fmt::formatter<std::string_view>::format(crossover.text(),
                                                        context);
    }
};
