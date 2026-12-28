// Prints the bytes of an integer in memory order.
// Idea: a little-endian machine stores the lowest byte first.

#include "utils/logger.hpp"

#include <cstdint>

void demo() {
    uint32_t val = 0x12345678;
    auto* p = reinterpret_cast<uint8_t*>(&val);
    // *p == 0x78 (LSB)

    for (int i = 0; i < 4; i++) {
        print(static_cast<int>(p[i]));
    }
}

auto main() -> int {
    demo();
    return 0;
}
