// Uses of Race that must not compile, see CMakeLists.txt. The compiler runs
// once per case, with the case defined. VALID must compile: without it, a
// broken setup would look like an expected error.

#include "utils/benchmark.hpp"

void use() {
#if defined(VALID)
    Race<std::vector<int>, int> race({.threads = 0});
    race.add("size", [](const std::vector<int>& nums) { return nums.size(); });
    race.add(
        "build", [](const std::vector<int>& nums) { return nums; },
        [](std::vector<int>& built, const auto&) { return built.size(); });
#elif defined(BUILD_WITHOUT_RESULT)
    Race<std::vector<int>> race;
    race.add(
        "build", [](const std::vector<int>& nums) { return nums; },
        [](std::vector<int>& built, const auto&) { return built.size(); });
#elif defined(WRONG_FUNCTION)
    // Form 2 only reads the input
    Race<std::vector<int>, int> race;
    race.add("changes", [](std::vector<int>& nums) { return nums.size(); });
#elif defined(BY_VALUE)
    // Would sort a copy
    Race<std::vector<int>> race;
    race.add("copy", [](std::vector<int> nums) { nums.clear(); });
#elif defined(OTHER_RESULT)
    Race<int, std::vector<int>> race;
    race.add("number", [](int n) { return n; });
#elif defined(CUT_RESULT)
    Race<int, int> race;
    race.add("half", [](int n) { return n / 2.0; });
#elif defined(NO_RESULT)
    Race<int, int> race;
    race.add("nothing", [](int) {});
#elif defined(WITHOUT_INPUT)
    Race<int, int> race;
    race.add(
        "built", [](int n) { return n; }, [](int& built) { return built; });
#endif
}
