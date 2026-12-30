// Uses of Benchmark that must not compile, see CMakeLists.txt. The compiler
// runs once per case, with the case defined. VALID must compile: without it, a
// broken setup would look like an expected error.

#include "utils/benchmark.hpp"

void use() {
#if defined(VALID)
    Benchmark<std::vector<int>, int> benchmark({.threads = 0});
    benchmark.add("size",
                  [](const std::vector<int>& nums) { return nums.size(); });
    benchmark.add(
        "build", [](const std::vector<int>& nums) { return nums; },
        [](std::vector<int>& built, const auto&) { return built.size(); });
#elif defined(BUILD_WITHOUT_RESULT)
    Benchmark<std::vector<int>> benchmark;
    benchmark.add(
        "build", [](const std::vector<int>& nums) { return nums; },
        [](std::vector<int>& built, const auto&) { return built.size(); });
#elif defined(WRONG_FUNCTION)
    // Form 2 only reads the input
    Benchmark<std::vector<int>, int> benchmark;
    benchmark.add("changes",
                  [](std::vector<int>& nums) { return nums.size(); });
#elif defined(BY_VALUE)
    // Would sort a copy
    Benchmark<std::vector<int>> benchmark;
    benchmark.add("copy", [](std::vector<int> nums) { nums.clear(); });
#elif defined(OTHER_RESULT)
    Benchmark<int, std::vector<int>> benchmark;
    benchmark.add("number", [](int n) { return n; });
#elif defined(CUT_RESULT)
    Benchmark<int, int> benchmark;
    benchmark.add("half", [](int n) { return n / 2.0; });
#elif defined(NO_RESULT)
    Benchmark<int, int> benchmark;
    benchmark.add("nothing", [](int) {});
#elif defined(WITHOUT_INPUT)
    Benchmark<int, int> benchmark;
    benchmark.add(
        "built", [](int n) { return n; }, [](int& built) { return built; });
#endif
}
