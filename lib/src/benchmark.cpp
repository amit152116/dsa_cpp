
#include <utils/benchmark.hpp>

#include <fstream>
#include <utility>

Benchmark::Benchmark(std::string label, bool log_to_file)
    : label_(std::move(label)),
      start_(Clock::now()),
      log_to_file_(log_to_file) {}

Benchmark::~Benchmark() {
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

[[nodiscard]] auto Benchmark::elapsed() const -> double {
    return std::chrono::duration_cast<
               std::chrono::duration<double, std::milli>>(Clock::now() - start_)
        .count();
}
