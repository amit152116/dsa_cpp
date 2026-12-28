#include <utils/logger.hpp>

#include <cstdint>

auto main(int /*argc*/, char* /*argv*/[]) -> int {
    uint32_t val = 0x12345678;
    auto*    p   = reinterpret_cast<uint8_t*>(&val);
    // *p == 0x78 (LSB)

    for (int i = 0; i < 4; i++) {
        print(static_cast<int>(p[i]));
    }
    return 0;
}
