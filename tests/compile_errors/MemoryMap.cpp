// Uses of FIELDS that must not compile, see CMakeLists.txt. The compiler runs
// once per case, with the case defined. VALID must compile: without it, a
// broken setup would look like an expected error.

#include "utils/memory_map.hpp"

struct Numbers {
    int a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q;
};

struct Flags {
    unsigned small : 3;
    int number;
};

class Secret {
    [[maybe_unused]] int hidden = 0;
};

void use() {
    MemoryMap map;
    [[maybe_unused]] Numbers numbers{};
    [[maybe_unused]] Flags flags{};
    [[maybe_unused]] Secret secret;
#if defined(VALID)
    map.add(FIELDS(numbers, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p));
#elif defined(TOO_MANY_FIELDS)
    map.add(FIELDS(numbers, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q));
#elif defined(NO_FIELDS)
    map.add(FIELDS(numbers));
#elif defined(BIT_FIELD)
    map.add(FIELDS(flags, small));
#elif defined(PRIVATE_MEMBER)
    map.add(FIELDS(secret, hidden));
#endif
}
