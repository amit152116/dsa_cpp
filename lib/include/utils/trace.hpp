#pragma once

#include "utils/check.hpp"
#include "utils/detail/trace_impl.hpp"
#include "utils/player.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Recording and replaying what an algorithm does to an array
// -----------------------------------------------------------------------------
// Usage:
//     template <typename T>
//     void my_sort(vector<T>& arr);     // a template, with T pivot = arr[0]
//
//     replay(vector<int>{3, 1, 2}, [](auto& arr) { my_sort(arr); });
//
//     // Without showing it, for checks:
//     auto trace = record(vector<int>{3, 1, 2},
//                         [](auto& arr) { my_sort(arr); });
//     trace.state_at(4);                // the array after 4 steps
//
// Steps are compares, swaps and writes. Reads are only counted.
// Use unqualified swap(a, b): std::swap(a, b) is logged as two writes.
//
// The algorithm must not resize the array or replace it with another one, as in
// arr = std::move(result). That is an error, also if it is undone later. Only
// an undone change during which no element is used can go unnoticed; the steps
// are still right then.
//
// Use one thread and an array of numbers. The algorithm can compare, copy and
// swap the elements, but not calculate or index with them, so counting sort
// does not work. Replays with more than about 30 elements are hard to follow.
// -----------------------------------------------------------------------------

struct Counts {
    size_t compares = 0;
    size_t swaps = 0;
    size_t writes = 0;
    size_t reads = 0;
};

template <typename T>
class Trace {
  public:

    Trace(std::vector<T> input, std::vector<T> result,
          std::vector<Step<T>> steps)
        : input_(std::move(input)),
          result_(std::move(result)),
          steps_(std::move(steps)) {}

    [[nodiscard]] auto steps() const -> size_t { return steps_.size(); }

    // The first step is 1
    [[nodiscard]] auto step(size_t k) const -> const Step<T>& {
        return steps_.at(k - 1);
    }

    // The array the algorithm produced
    [[nodiscard]] auto result() const -> const std::vector<T>& {
        return result_;
    }

    // The array after k steps, rebuilt from the input
    [[nodiscard]] auto state_at(size_t k) const -> std::vector<T> {
        auto state = input_;
        for (size_t i = 1; i <= k; i++) {
            const auto& current = step(i);
            if (current.kind == StepKind::SWAP) {
                std::swap(state[*current.a_index], state[*current.b_index]);
            } else if (current.kind == StepKind::WRITE) {
                state[*current.a_index] = current.a;
            }
        }
        return state;
    }

    // What happened in the first k steps
    [[nodiscard]] auto counts_at(size_t k) const -> Counts {
        Counts counts;
        for (size_t i = 1; i <= k; i++) {
            switch (step(i).kind) {
                case StepKind::COMPARE: counts.compares++; break;
                case StepKind::SWAP   : counts.swaps++; break;
                case StepKind::WRITE  : counts.writes++; break;
            }
            counts.reads = step(i).reads;
        }
        return counts;
    }

    // The array after k steps as text: a header and one row per element. Every
    // line is cut to `width` characters. `height` is the most lines to return,
    // header included: 0 means no limit, 1 only the header, and n the header
    // and up to n - 1 rows around the step.
    [[nodiscard]] auto frame(size_t k, int width,
                             int height) const -> std::string {
        const Step<T>* current = k == 0 ? nullptr : &step(k);
        std::string header = "start";
        if (current) {
            const auto counts = counts_at(k);
            header = fmt::format(
                "step {}   {:<25} compares {}  swaps {}  writes {}  reads {}",
                k, trace_detail::describe(*current), counts.compares,
                counts.swaps, counts.writes, counts.reads);
        }
        const auto rows = trace_detail::draw_rows(state_at(k), current, width);

        size_t marked = 0;
        if (current) {
            marked = current->a_index.value_or(current->b_index.value_or(0));
        }
        return player_detail::fit(header, rows, marked, width, height);
    }

  private:

    std::vector<T> input_;
    std::vector<T> result_;
    std::vector<Step<T>> steps_;
};

// Runs algorithm(array) on a copy of the input and logs every step.
// Throws std::logic_error if the algorithm resized or replaced the array.
template <typename T, typename Algorithm>
auto record(const std::vector<T>& input, Algorithm algorithm) -> Trace<T> {
    using Traced = trace_detail::Traced<T>;
    std::vector<Traced> array(input.begin(), input.end());
    const Traced* data = array.data();

    trace_detail::Recorder<T> recorder;
    recorder.array = &array;
    recorder.begin = reinterpret_cast<uintptr_t>(data);
    recorder.end = recorder.begin + array.size() * sizeof(Traced);
    recorder.capacity_end = recorder.begin + array.capacity() * sizeof(Traced);
    {
        trace_detail::Recording<T> recording(recorder);
        algorithm(array);
    }
    if (recorder.resized || array.data() != data ||
        array.size() != input.size()) {
        throw std::logic_error(
            "record: the algorithm resized or replaced the array");
    }

    std::vector<T> result;
    for (const auto& element : array) {
        result.push_back(element.value);
    }
    return Trace<T>(input, std::move(result), std::move(recorder.steps));
}

// Records algorithm(array) on a copy of the input, then steps through it.
// See utils/player.hpp for the keys.
template <typename T, typename Algorithm>
void replay(const std::vector<T>& input, Algorithm algorithm) {
    const auto trace = record(input, algorithm);
    play(trace.steps(), [&trace](size_t k) {
        const auto [width, height] = player_detail::frame_size();
        return trace.frame(k, width, height);
    });
}

// Self-check for traced sorting functions, like sorts_correctly(): the steps
// must lead from the input to the sorted array. Stops at the first failure.
template <typename SortFunction>
auto traces_correctly(SortFunction sort_function) -> bool {
    std::mt19937 generator(42);
    for (int round = 0; round < 200; round++) {
        std::vector<int> input(generator() % 31);
        for (auto& num : input) {
            num = static_cast<int>(generator() % 11) - 5;
        }
        auto sorted = input;
        std::sort(sorted.begin(), sorted.end());

        auto trace = record(input, sort_function);
        auto name = fmt::format("tracing {}", input);
        if (!check_equal(trace.state_at(0), input, name + ", start") ||
            !check_equal(trace.result(), sorted, name + ", result") ||
            !check_equal(trace.state_at(trace.steps()), trace.result(),
                         name + ", rebuilt")) {
            return false;
        }
    }
    return true;
}
