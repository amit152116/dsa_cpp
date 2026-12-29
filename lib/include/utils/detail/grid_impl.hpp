#pragma once

// Internals of utils/grid.hpp. Include that file instead.

#include <fmt/format.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class Grid;

namespace grid_detail {

// One visited cell. Cells are numbered row by row.
struct Visit {
    size_t cell = 0;
    std::string costs;  // ", cost 3 + 8", empty without a cost
    bool is_again = false;
    std::vector<size_t> opened;  // until the next visit
};

// The entry of a waiting cell that a heap would return first
struct Waiting {
    bool has_cost = false;
    double total = 0;   // cost and estimate
    std::string costs;  // ", cost 3 + 8", empty without a cost
};

struct Recorder {
    // With the last step, which shows the path
    static constexpr size_t max_steps = 10'000;

    const Grid* grid = nullptr;
    std::vector<size_t> opened_first;  // before the first visit
    std::vector<Visit> visits;
    std::vector<Waiting> waiting;  // for every cell
    std::vector<bool> is_opened;
    std::vector<bool> is_visited;
    std::exception_ptr failure;  // to throw again if the algorithm catches it

    Recorder(const Grid& recorded, size_t cells, size_t start)
        : grid(&recorded), waiting(cells), is_opened(cells), is_visited(cells) {
        is_opened[start] = true;
    }

    template <typename Error>
    [[noreturn]] void stop(const Error& error) {
        // The first error is the cause of later ones
        if (!failure) { failure = std::make_exception_ptr(error); }
        std::rethrow_exception(failure);
    }

    void add_open(size_t cell, Waiting entry) {
        is_opened[cell] = true;
        (visits.empty() ? opened_first : visits.back().opened).push_back(cell);

        // An algorithm may push a cell again while it waits
        const auto& old = waiting[cell];
        if (old.has_cost && entry.has_cost && old.total <= entry.total) {
            return;
        }
        waiting[cell] = std::move(entry);
    }

    void add_visit(size_t cell, const std::string& name) {
        if (!is_opened[cell]) {
            stop(std::logic_error(fmt::format(
                "record_search: {} is visited, but was never opened. Call "
                "grid.open() where the algorithm adds a cell to its queue",
                name)));
        }
        if (visits.size() + 1 == max_steps) {
            stop(std::length_error(fmt::format(
                "record_search: more than {} steps, use a smaller map, or "
                "check "
                "that the search does not visit cells again and again",
                max_steps)));
        }
        visits.push_back({cell, waiting[cell].costs, is_visited[cell], {}});
        waiting[cell] = {};
        is_visited[cell] = true;
    }
};

// The running recording, or null. Then nothing is recorded.
inline Recorder* g_recorder = nullptr;

// Records while it lives, also if the algorithm throws
class Recording {
  public:

    explicit Recording(Recorder& recorder) : previous_(g_recorder) {
        g_recorder = &recorder;
    }

    ~Recording() { g_recorder = previous_; }

    Recording(const Recording&) = delete;
    auto operator=(const Recording&) -> Recording& = delete;

  private:

    Recorder* previous_;
};

}  // namespace grid_detail
