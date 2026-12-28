#pragma once
#include <fmt/color.h>
#include <fmt/core.h>

#include <chrono>
#include <fstream>
#include <string>
#include <utility>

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
