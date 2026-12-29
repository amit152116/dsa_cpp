#pragma once

#include "utils/detail/recursion_impl.hpp"
#include "utils/player.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Recording and replaying recursive calls
// -----------------------------------------------------------------------------
// Usage:
//     auto fib(int n) -> int {
//         TRACE_CALL(n);                             // the first line
//         if (n < 2) { return TRACE_RETURN(n); }     // optional: shows results
//         return TRACE_RETURN(fib(n - 1) + fib(n - 2));
//     }
//
//     replay_calls([] { fib(4); });
//
//     // Without showing it, for checks:
//     auto calls = record_calls([] { fib(4); });
//     calls.total();       // 9 calls
//     calls.different();   // 5 of them with different arguments
//
// Every call has two steps: its start, and its end by return or exception.
//
// A call is marked "repeated" if one with the same listed arguments came
// before. So list every argument that changes the result, but not the ones that
// only carry data: TRACE_CALL(sum), not TRACE_CALL(sum, coins, dp).
//
// TRACE_RETURN shows the value before it is converted to the return type. It
// copies a local variable; write TRACE_RETURN(std::move(x)) to move it. Do not
// use it in a function that returns decltype(auto).
//
// Use one thread and a small input: about 60 calls are easy to follow, and more
// than 10,000 are an error (in a destructor, the program ends). Without a
// recording, TRACE_CALL costs a few nanoseconds per call. Remove it before
// timing a function.
// -----------------------------------------------------------------------------

// Records the call of the function it is in. List the arguments to show.
#define TRACE_CALL(...)                       \
    recursion_detail::CallGuard trace_call_ { \
        __func__ __VA_OPT__(, ) __VA_ARGS__   \
    }

// Shows the result: return TRACE_RETURN(x). Needs TRACE_CALL in the function.
#define TRACE_RETURN(...) trace_call_.result(__VA_ARGS__)

class CallTrace {
  public:

    explicit CallTrace(recursion_detail::Recorder recorder)
        : calls_(std::move(recorder.calls)),
          steps_(std::move(recorder.steps)),
          different_(recorder.names.size()) {}

    [[nodiscard]] auto steps() const -> size_t { return steps_.size(); }

    [[nodiscard]] auto total() const -> size_t { return calls_.size(); }

    // Calls with different names or arguments
    [[nodiscard]] auto different() const -> size_t { return different_; }

    // What happened in step k, for example "return fib(1) = 1". The first is 1.
    [[nodiscard]] auto step_text(size_t k) const -> std::string {
        const auto& step = steps_.at(k - 1);
        const auto& call = calls_[step.call];
        switch (step.kind) {
            case Kind::CALL  : return "call " + call.name;
            case Kind::RETURN: return "return " + call.name + result_of(call);
            case Kind::THROW : return "throw from " + call.name;
        }
        return "";
    }

    // The call tree after k steps as text: a header and one row per call. Every
    // line is cut to `width` characters. `height` is the most lines to return,
    // header included: 0 means no limit, 1 only the header, and n the header
    // and up to n - 1 rows around the current call.
    [[nodiscard]] auto frame(size_t k, int width,
                             int height) const -> std::string {
        if (k == 0) {
            return player_detail::fit("start", {}, 0, width, height);
        }

        size_t started = 0;
        size_t repeated = 0;
        std::vector<std::string> endings(calls_.size());
        for (size_t i = 0; i < k; i++) {
            const auto& [kind, index] = steps_.at(i);
            if (kind == Kind::CALL) {
                started++;
                if (calls_[index].is_repeated) { repeated++; }
            } else {
                endings[index] =
                    kind == Kind::THROW ? " threw" : result_of(calls_[index]);
            }
        }
        const size_t current = steps_[k - 1].call;
        const auto header =
            fmt::format("step {}   {:<25} calls {}  repeated {}  depth {}", k,
                        step_text(k), started, repeated, calls_[current].depth);
        return player_detail::fit(header,
                                  rows(started, current, endings, width),
                                  current, width, height);
    }

  private:

    using Kind = recursion_detail::StepKind;

    static auto result_of(const recursion_detail::Call& call) -> std::string {
        return call.result ? " = " + *call.result : "";
    }

    // One row for each of the first `started` calls. The branches are those of
    // the finished tree, so that they do not change from step to step.
    [[nodiscard]] auto rows(size_t started, size_t current,
                            const std::vector<std::string>& endings,
                            int width) const -> std::vector<std::string> {
        std::vector<std::optional<size_t>> last_child(calls_.size());
        for (size_t i = 0; i < calls_.size(); i++) {
            if (calls_[i].parent) { last_child[*calls_[i].parent] = i; }
        }

        std::vector<std::string> rows;
        std::vector<std::string> indents(started);  // for the children
        int widest = 0;
        for (size_t i = 0; i < started; i++) {
            const auto& call = calls_[i];
            std::string row = " ";
            indents[i] = " ";
            if (call.parent) {
                const auto& indent = indents[*call.parent];
                const bool is_last = last_child[*call.parent] == i;
                row = indent + (is_last ? "└── " : "├── ");
                // Stop growing once the branches of the children are cut
                const bool is_visible =
                    static_cast<size_t>(width) + 8 > 4 * call.depth;
                indents[i] = indent;
                if (is_visible) { indents[i] += is_last ? "    " : "│   "; }
            }
            row += call.name + endings[i];
            if (call.is_repeated) { row += "  repeated"; }
            widest = std::max(widest, player_detail::count_characters(row));
            rows.push_back(std::move(row));
        }

        // Keep the marker inside the window if its own row leaves room
        const int own = player_detail::count_characters(rows[current]);
        const int column = std::max(own, std::min(widest, width - 4));
        rows[current] +=
            std::string(static_cast<size_t>(column - own + 3), ' ') + "<";
        return rows;
    }

    std::vector<recursion_detail::Call> calls_;
    std::vector<recursion_detail::Step> steps_;
    size_t different_;
};

// Runs function() and records the calls of every function with TRACE_CALL.
// Throws std::length_error after 10,000 calls.
template <typename Function>
auto record_calls(Function function) -> CallTrace {
    recursion_detail::Recorder recorder;
    {
        recursion_detail::Recording recording(recorder);
        static_cast<void>(function());
    }
    // The algorithm may have caught the error
    if (recorder.is_full) { recursion_detail::Recorder::stop(); }
    return CallTrace(std::move(recorder));
}

// Records the calls of function(), then steps through the call tree.
// See utils/player.hpp for the keys.
template <typename Function>
void replay_calls(Function function) {
    const auto calls = record_calls(function);
    play(calls.steps(), [&calls](size_t k) {
        const auto [width, height] = player_detail::frame_size();
        return calls.frame(k, width, height);
    });
}
