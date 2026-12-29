// Tests of utils/memory_map.hpp: bytes, fields, padding, pointers and copies.
// The uses that must not compile are in tests/compile_errors/MemoryMap.cpp.

#include "utils/check.hpp"
#include "utils/memory_map.hpp"

#include <bits/stdc++.h>
using namespace std;

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/asan_interface.h>
#endif

auto address_of(const void* pointer) -> string {
    return fmt::format("{:#x}", reinterpret_cast<uintptr_t>(pointer));
}

// The bytes of an address as they are drawn, without a mark at the ends
auto bytes_of(const void* pointer) -> string {
    array<unsigned char, sizeof(pointer)> bytes{};
    memcpy(bytes.data(), &pointer, sizeof(pointer));
    return fmt::format("{:02x}", fmt::join(bytes, "  "));
}

auto has(const string& text, const string& part) -> bool {
    return text.find(part) != string::npos;
}

// The lines without the header
auto rows_of(const string& text) -> string {
    return text.substr(text.find('\n') + 1);
}

auto header_of(const string& text) -> string {
    return text.substr(0, text.find('\n'));
}

auto throws_invalid_argument(const function<void()>& function) -> bool {
    try {
        function();
    } catch (const invalid_argument&) { return true; }
    return false;
}

// ------------------------------ Blocks and bytes -----------------------------

void check_blocks() {
    MemoryMap map;
    const uint32_t number = 0x12345678;
    map.add("number", number);
    check_equal(map.text(),
                "number: 4 bytes at " + address_of(&number) +
                    "\n +0    78  56  34  12\n",
                "one number, lowest byte first");

    const array<uint8_t, 11> bytes = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 255};
    MemoryMap uneven;
    uneven.add("bytes", bytes);
    check_equal(rows_of(uneven.text()),
                string(" +0    01  02  03  04  05  06  07  08\n"
                       " +8    09  0a  ff\n"),
                "11 bytes");

    const array<int, 4> numbers = {1, 2, 3, -1};
    MemoryMap arrays;
    arrays.add_array("numbers", numbers.data(), 3, 4);
    arrays.add_array("one", numbers.data(), 1);
    check_equal(arrays.text(),
                "numbers: 16 bytes at " + address_of(numbers.data()) +
                    ", 4 unused\n"
                    " +0   [01  00  00  00][02  00  00  00]  "
                    "[0] = 1, [1] = 2\n"
                    " +8   [03  00  00  00] ..  ..  ..  ..   [2] = 3\n"
                    "\n"
                    "one: 4 bytes at " +
                    address_of(numbers.data()) +
                    "\n +0   [01  00  00  00]                  [0] = 1\n",
                "arrays");

    MemoryMap empty;
    empty.add_array("empty", static_cast<int*>(nullptr), 0);
    check_equal(empty.text(), string("empty: 0 bytes\n"), "empty array");
    check_equal(MemoryMap().text(), string(), "no blocks");

    const string text = "a string\n!";
    MemoryMap characters;
    characters.add_array("text", text.data(), text.size(), text.size() + 1);
    check_equal(rows_of(characters.text()),
                string(" +0    61  20  73  74  72  69  6e  67   \"a string\"\n"
                       " +8    0a  21  ..                       \".!\"\n"),
                "characters");

    const array<char, 136> large{};
    for (auto [size, more] : vector<pair<size_t, string>>{
             {128, ""                 },
             {129, " ... 1 more row\n"},
             {136, " ... 1 more row\n"}
    }) {
        MemoryMap rows;
        rows.add_array("large", large.data(), size);
        auto lines = rows_of(rows.text());
        check_equal(ranges::count(lines, '\n'), more.empty() ? 16 : 17,
                    fmt::format("rows of {} bytes", size));
        check_equal(
            lines.ends_with(" +120  00  00  00  00  00  00  00  00\n" + more),
            true, fmt::format("end of {} bytes", size));
    }
    const array<int, 70> many{};
    MemoryMap rows;
    rows.add("many", many);
    check_equal(rows.text().ends_with(" ... 19 more rows\n"), true, "19 more");

    check_equal(throws_invalid_argument(
                    [&] { MemoryMap().add_array("a", numbers.data(), 3, 2); }),
                true, "more elements than capacity");
    check_equal(throws_invalid_argument([&] {
                    MemoryMap().add_array("a", static_cast<int*>(nullptr), 0,
                                          2);
                }),
                true, "null with a capacity");
}

void check_copies() {
    struct Pair {
        int a;
        int b;
    };

    auto object = make_unique<Pair>(Pair{1, 2});
    auto listed = make_unique<Pair>(Pair{3, 4});
    auto elements = make_unique<int[]>(4);
    iota(elements.get(), elements.get() + 4, 5);
#if defined(__SANITIZE_ADDRESS__)
    // Reading the unused elements is now an error
    ASAN_POISON_MEMORY_REGION(elements.get() + 2, 2 * sizeof(int));
#endif
    MemoryMap map;
    map.add("object", *object);
    map.add(FIELDS(*listed, a, b));
    map.add_array("elements", elements.get(), 2, 4);
    auto before = map.text();
    check_equal(has(before, "[05  00  00  00][06  00  00  00]"), true,
                "elements");
    check_equal(has(before, "[03  00  00  00][04  00  00  00]  a = 3, b = 4"),
                true, "fields");

    *object = {9, 9};
    *listed = {9, 9};
    elements[0] = 9;
    check_equal(map.text(), before, "source changed");
#if defined(__SANITIZE_ADDRESS__)
    ASAN_UNPOISON_MEMORY_REGION(elements.get() + 2, 2 * sizeof(int));
#endif
    object.reset();
    listed.reset();
    elements.reset();
    check_equal(map.text(), before, "source destroyed");
}

// ----------------------------------- Fields ----------------------------------

struct Order {
    char side;
    double price;
    bool is_open;
    int count;
};

struct Aligned {
    char first;
    alignas(16) int value;
    char last;
};

struct alignas(32) AlignedStruct {
    int value;
};

struct alignas(64) AlignedBoth {
    char first;
    alignas(16) int value;
};

struct [[gnu::packed]] Packed {
    char first;
    int value;
    char last;
};

struct Base {
    long long hidden;
};

struct Derived : Base {
    int value;
};

struct Virtual {
    virtual ~Virtual() = default;
    int value = 1;
};

struct Sixteen {
    char a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p;
};

void check_fields() {
    const string missing = "some fields may be missing in FIELDS";
    const Order order{'B', 99.5, true, 3};
    MemoryMap map;
    map.add(FIELDS(order, side, price, is_open, count));
    check_equal(map.text(),
                "order: 24 bytes at " + address_of(&order) +
                    ", 10 padding, 16 bytes if sorted by alignment\n"
                    " +0   [42] ..  ..  ..  ..  ..  ..  ..   side = 'B'\n"
                    " +8   [00  00  00  00  00  e0  58  40]  price = 99.5\n"
                    " +16  [01] ..  ..  .. [03  00  00  00]  is_open = true, "
                    "count = 3\n",
                "picture of the design");

    // The brackets stand at the real offsets
    auto rows = rows_of(map.text());
    for (size_t offset : {offsetof(Order, side), offsetof(Order, price),
                          offsetof(Order, is_open), offsetof(Order, count)}) {
        istringstream lines(rows);
        string line;
        for (size_t row = 0; row <= offset / 8; row++) {
            getline(lines, line);
        }
        check_equal(line[6 + 4 * (offset % 8)], '[',
                    fmt::format("offset {}", offset));
    }

    auto header = [](auto block) {
        MemoryMap map;
        map.add(std::move(block));
        auto text = header_of(map.text());
        // Without the name and the address
        return text.substr(text.find(':') + 2,
                           text.find(" at ") - text.find(':') - 2) +
               text.substr(min(text.find(',', text.find(" at ")), text.size()));
    };

    struct Sorted {
        double a;
        int b;
        char c;
    };

    const Sorted sorted{};
    const Aligned aligned{};
    const AlignedStruct aligned_struct{};
    const AlignedBoth aligned_both{};
    const Packed packed{};
    check_equal(header(FIELDS(sorted, a, b, c)), string("16 bytes, 3 padding"),
                "sorting does not help");
    check_equal(header(FIELDS(sorted, c, a, b)), string("16 bytes, 3 padding"),
                "listed in another order");
    check_equal(header(FIELDS(aligned, first, value, last)),
                string("32 bytes, 26 padding, 16 bytes if sorted by alignment"),
                "alignas on a member");
    check_equal(header(FIELDS(aligned_struct, value)),
                string("32 bytes, 28 padding"), "alignas on the struct");
    check_equal(header(FIELDS(aligned_both, first, value)),
                string("64 bytes, 59 padding"), "alignas on both");
    check_equal(header(FIELDS(packed, first, value, last)), string("6 bytes"),
                "packed");
    MemoryMap packed_map;
    packed_map.add(FIELDS(packed, first, value, last));
    check_equal(rows_of(packed_map.text()),
                string(" +0   [00][00  00  00  00][00]          "
                       "first = 0, value = 0, last = 0\n"),
                "packed fields touch");

    const Derived derived{};
    const Virtual with_virtual;
    check_equal(header(FIELDS(order, price, is_open, count)),
                "24 bytes, " + missing, "missing at the start");
    check_equal(header(FIELDS(order, side, is_open, count)),
                "24 bytes, " + missing, "missing in the middle");
    check_equal(header(FIELDS(order, side, price)), "24 bytes, " + missing,
                "missing at the end");
    check_equal(header(FIELDS(derived, value)), "16 bytes, " + missing,
                "missing base class");
    check_equal(header(FIELDS(with_virtual, value)), "16 bytes, " + missing,
                "virtual function");
    check_equal(header(FIELDS(order, side, price, count)),
                "24 bytes, " + missing, "missing bool before an int");

    struct Small {
        char a;
        char b;
        int c;
    };

    const Small small{};
    check_equal(header(FIELDS(small, a, c)), string("8 bytes, 3 padding"),
                "a small missing field looks like padding");

    enum class Color : uint8_t { RED, GREEN };

    struct Values {
        Order order;
        Color color;
        uint8_t small;
        char tab;
        char name[10];
        const float ratio;
        string text;
    };

    const Values values{order,      Color::GREEN, 200,   '\t',
                        "0123\n67", 0.5F,         "text"};
    const auto* pointer = &values;
    MemoryMap nested;
    nested.add(FIELDS(*pointer, order, color, small, tab, name, ratio, text));
    auto text = nested.text();
    check_equal(text.starts_with("*pointer: "), true, "name of an expression");
    check_equal(has(text, "  order\n"), true, "nested struct");
    check_equal(
        has(text, "  color = 1, small = 200, tab = 9, name = \"0123.\"\n"),
        true, "enum, small numbers and characters: " + text);
    check_equal(has(text, "  \"67\"\n"), true, "characters in the next row");
    check_equal(has(text, "  ratio = 0.5\n"), true, "const field");
    check_equal(has(text, "  text\n"), true, "other types");

    const Sixteen sixteen{};
    check_equal(
        header(FIELDS(sixteen, a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p)),
        string("16 bytes"), "16 fields");
    const Base one{};
    check_equal(header(FIELDS(one, hidden)), string("8 bytes"), "1 field");

    struct Outside {
        int& reference;
        int value;
    };

    int target = 0;
    const Outside outside{target, 1};
    string message;
    try {
        MemoryMap().add(FIELDS(outside, value, reference));
    } catch (const invalid_argument& error) { message = error.what(); }
    check_equal(has(message, "reference"), true, "names the reference");
}

struct WithStatic {
    inline static int shared = 0;
    int value = 0;
};

void check_static_member() {
    const WithStatic object;
    check_equal(throws_invalid_argument(
                    [&] { MemoryMap().add(FIELDS(object, shared)); }),
                true, "static member");
}

// ---------------------------------- Pointers ---------------------------------

struct Links {
    const void* first;
    const void* second;
};

// The notes at the end of the rows
auto notes_of(const MemoryMap& map) -> vector<string> {
    vector<string> notes;
    istringstream lines(map.text());
    for (string line; getline(lines, line);) {
        if (line.starts_with(" +") && line.size() > 40) {
            notes.push_back(line.substr(40));
        }
    }
    return notes;
}

void check_pointers() {
    // The second array keeps other variables away from the end of the first
    alignas(8) const array<array<int, 4>, 2> storage = {{{1, 2, 3, 4}}};
    const auto& numbers = storage[0];
    const auto* begin = numbers.data();
    int unknown = 0;

    auto notes = [&](const void* first, const void* second) {
        const Links links{first, second};
        MemoryMap map;
        map.add(FIELDS(links, first, second));
        map.add("numbers", numbers);
        auto result = notes_of(map);

        // Without a list, the same arrows are guesses
        MemoryMap guesses;
        guesses.add("numbers", numbers);
        guesses.add("links", links);
        vector<string> expected;
        for (const auto& note : result) {
            auto arrow = note.find("-> ");
            if (arrow != string::npos && !has(note, "0x")) {
                expected.push_back("maybe " + note.substr(arrow));
            }
        }
        check_equal(notes_of(guesses), expected, "guesses");
        return result;
    };
    using Notes = vector<string>;
    check_equal(notes(begin, begin + 3),
                Notes{"first -> numbers +0", "second -> numbers +12"},
                "start and middle");
    check_equal(notes(begin + 4, nullptr),
                Notes{"first -> end of numbers", "second = null"},
                "end and null");
    check_equal(
        notes(&unknown, begin),
        Notes{"first -> " + address_of(&unknown), "second -> numbers +0"},
        "unknown address");

    Links self{};
    self.first = &self.second;
    self.second = &self;
    MemoryMap itself;
    itself.add(FIELDS(self, first, second));
    check_equal(notes_of(itself),
                Notes{"first -> self +8", "second -> self +0"}, "itself");

    // Two blocks that touch: numbers 0 and 1, then 2 and 3
    for (bool is_reversed : {false, true}) {
        const Links links{begin + 2, begin + 4};
        MemoryMap map;
        map.add(FIELDS(links, first, second));
        if (is_reversed) { map.add_array("right", begin + 2, 2); }
        map.add_array("left", begin, 2);
        if (!is_reversed) { map.add_array("right", begin + 2, 2); }
        auto result = notes_of(map);
        result.resize(2);
        check_equal(result,
                    Notes{"first -> right +0", "second -> end of right"},
                    "blocks that touch");
    }

    struct Outer {
        long long before;
        int inner[2];
        long long after;
    };

    const array<Outer, 2> outers{};  // nothing else lies behind the first
    const Outer& outer = outers[0];
    const auto* start = reinterpret_cast<const char*>(&outer);
    for (bool is_reversed : {false, true}) {
        for (auto [offset, target] : vector<pair<int, string>>{
                 {12, "inner +4"    },
                 {8,  "inner +0"    },
                 {4,  "outer +4"    },
                 {16, "outer +16"   },
                 {24, "end of outer"}
        }) {
            const Links links{start + offset, nullptr};
            MemoryMap map;
            map.add(FIELDS(links, first, second));
            if (is_reversed) { map.add("inner", outer.inner); }
            map.add("outer", outer);
            if (!is_reversed) { map.add("inner", outer.inner); }
            map.add("copy", outer.inner);
            check_equal(notes_of(map).at(0), "first -> " + target,
                        fmt::format("offset {} of overlapping blocks", offset));
        }
    }

    // A number with the value of an address
    struct Number {
        uintptr_t value;
    };

    const Number number{reinterpret_cast<uintptr_t>(begin)};
    MemoryMap guessed;
    guessed.add("number", number);
    guessed.add("numbers", numbers);
    check_equal(notes_of(guessed), Notes{"maybe -> numbers +0"}, "wrong guess");
    MemoryMap listed;
    listed.add(FIELDS(number, value));
    listed.add("numbers", numbers);
    check_equal(notes_of(listed),
                Notes{fmt::format("value = {}", number.value)},
                "a listed number is no pointer");

    // Bytes at an odd address that look like a pointer are not aligned
    struct [[gnu::packed]] Shifted {
        int before;
        const int* pointer;
        int after;
    };

    alignas(8) const Shifted shifted{0, begin, 0};
    MemoryMap unaligned;
    unaligned.add("shifted", shifted);
    unaligned.add("numbers", numbers);
    check_equal(notes_of(unaligned), Notes{}, "not aligned");

    const array<const int*, 2> pointers = {begin + 1, nullptr};
    MemoryMap array_map;
    array_map.add_array("pointers", pointers.data(), 2);
    array_map.add("numbers", numbers);
    check_equal(notes_of(array_map), Notes{"[0] -> numbers +4", "[1] = null"},
                "array of pointers");
}

// Facts that the first review found missing or wrong
void check_unusual_fields() {
    const string missing = "some fields may be missing in FIELDS";
    auto text_of = [](auto block) {
        MemoryMap map;
        map.add(std::move(block));
        return map.text();
    };
    auto check_header = [&](auto block, const string& facts,
                            const string& name) {
        auto header = header_of(text_of(std::move(block)));
        auto comma = header.find(',');
        check_equal(comma == string::npos ? "" : header.substr(comma + 2),
                    facts, name);
    };

    // Fields of nested structs and base classes, all listed
    struct Inner {
        int x;
        char c;
    };

    struct WithInner {
        Inner inner;
        char d;
    };

    struct InnerLast {
        int a;

        struct {
            char x;
            double y;
        } inner;
    };

    struct FromBase : Inner {
        char d;
    };

    struct AlignedInner {
        char a;

        struct {
            alignas(32) int q;
        } inner;
    };

    struct alignas(16) AlignedBase {
        int q;
    };

    struct FromAligned : AlignedBase {
        char c;
    };

    const WithInner with_inner{};
    const InnerLast inner_last{};
    const FromBase from_base{};
    const AlignedInner aligned_inner{};
    const FromAligned from_aligned{};
    check_header(FIELDS(with_inner, inner.x, inner.c, d), "6 padding",
                 "nested struct, without a size that sorting cannot reach");
    check_header(FIELDS(inner_last, a, inner.x, inner.y), "11 padding",
                 "nested struct at the end");
    check_header(FIELDS(from_base, x, c, d),
                 fmt::format("{} padding", sizeof(FromBase) - 6), "base class");
    check_header(FIELDS(aligned_inner, a, inner.q), "59 padding",
                 "alignas in a nested struct");
    check_header(FIELDS(from_aligned, q, c),
                 fmt::format("{} padding", sizeof(FromAligned) - 5),
                 "alignas on a base class");
    check_header(FIELDS(with_inner, inner.x), missing, "nested, incomplete");

    struct WithUnion {
        char a;

        union {
            int i;
            char f;
        };

        char b;
        double d;
        char c;
    };

    const WithUnion with_union{};
    check_header(FIELDS(with_union, a, i, f, b, d, c), "17 padding",
                 "fields that overlap");

    struct Empty {};

    struct WithEmpty {
        [[no_unique_address]] Empty empty;
        int value;
    };

    const WithEmpty with_empty{};
    check_header(FIELDS(with_empty, empty, value), "", "empty field");

    // By alignment: 8 + 12 + 1, rounded up to 24. By size it would be 32.
    struct Long {
        char c;
        double d;
        char text[12];
    };

    const Long with_text{};
    check_header(FIELDS(with_text, c, d, text),
                 "11 padding, 24 bytes if sorted by alignment",
                 "sorted by alignment, not by size");

    // Elements of an array
    struct Tree {
        int val;
        const Tree* children[2];
        int numbers[2];
    };

    const Tree leaf{};
    const Tree root{
        1, {&leaf, nullptr},
         {5,     6      }
    };
    MemoryMap tree;
    tree.add(
        FIELDS(root, val, children[0], children[1], numbers[0], numbers[1]));
    tree.add("leaf", leaf);
    auto notes = notes_of(tree);
    check_equal(
        notes,
        vector<string>{"val = 1", "children[0] -> leaf +0",
                       "children[1] = null", "numbers[0] = 5, numbers[1] = 6"},
        "array elements");

    struct Signs {
        char negative;
        char lowest;
        signed char number;
    };

    const Signs signs{static_cast<char>(-1), static_cast<char>(-128), -1};
    check_equal(has(text_of(FIELDS(signs, negative, lowest, number)),
                    "negative = -1, lowest = -128, number = -1"),
                true, "negative characters");

    struct Three {
        char a;
        char b;
        char c;
    };

    const Three three{'x', 'y', 'z'};
    check_equal(
        has(text_of(FIELDS(three, c, a, b)), "a = 'x', b = 'y', c = 'z'"), true,
        "notes in the order of the bytes");

    // One field over three rows
    struct Wide {
        int before;
        array<int, 4> wide;
    };

    const Wide wide{
        1, {2, 3, 4, 5}
    };
    check_equal(rows_of(text_of(FIELDS(wide, before, wide))),
                string(" +0   [01  00  00  00][02  00  00  00   "
                       "before = 1, wide\n"
                       " +8    03  00  00  00  04  00  00  00\n"
                       " +16   05  00  00  00]\n"),
                "field over three rows");

    string message;
    try {
        const auto make = [] { return Three{'a', 'b', 'c'}; };
        MemoryMap().add(FIELDS(make(), a, b, c));
    } catch (const invalid_argument& error) { message = error.what(); }
    check_equal(message.empty() || has(message, "temporary"), true,
                "names a temporary object: " + message);

    // A reference to the byte right behind the object
    struct Behind {
        const int* pointer;
        const int& other;
    };

    alignas(Behind) array<char, sizeof(Behind) + sizeof(int)> memory{};
    auto* behind = new (memory.data())
        Behind{nullptr, *new (memory.data() + sizeof(Behind)) int(7)};
    check_equal(throws_invalid_argument(
                    [&] { MemoryMap().add(FIELDS(*behind, pointer, other)); }),
                true, "reference to the byte behind the object");
}

void check_unusual_arrays() {
    // 128 bytes are 42.7 elements, so the last one is cut
    const vector<array<char, 3>> triples(50);
    MemoryMap map;
    map.add_array("triples", triples.data(), triples.size());
    check_equal(has(map.text(), "[42]"), true, "element that is cut");

    // A huge capacity costs no memory
    const int number = 7;
    MemoryMap large;
    large.add_array("large", &number, 1, size_t{1} << 40U);
    check_equal(
        has(large.text(), fmt::format(", {} unused", (size_t{1} << 42U) - 4)),
        true, "huge capacity");
    check_equal(throws_invalid_argument([&] {
                    MemoryMap().add_array("large", &number, 1,
                                          (size_t{1} << 62U) + 1);
                }),
                true, "capacity that no memory has");

    volatile int changing = 3;
    MemoryMap with_volatile;
    with_volatile.add_array("changing", &changing, 1);
    check_equal(has(with_volatile.text(), "[0] = 3"), true, "volatile");

    // Two blocks end at the same address, one is empty
    struct Outer {
        long long before;
        long long last;
    };

    const array<Outer, 2> outers{};  // nothing else lies behind the first
    const Outer& outer = outers[0];
    const Links links{&outer + 1, nullptr};
    MemoryMap ends;
    ends.add(FIELDS(links, first, second));
    ends.add("outer", outer);
    ends.add("last", outer.last);
    ends.add_array("nothing", &outer + 1, 0);
    check_equal(notes_of(ends).at(0), string("first -> end of last"),
                "smallest block that ends there, without empty ones");

    // The address decides what is aligned, not the offset
    struct [[gnu::packed]] Shifted {
        int before;
        const Outer* pointer;
    };

    alignas(8) array<char, 24> memory{};
    const auto* shifted = new (memory.data() + 4) Shifted{0, &outer};
    MemoryMap aligned;
    aligned.add("shifted", *shifted);
    aligned.add("outer", outer);
    check_equal(notes_of(aligned), vector<string>{"maybe -> outer +0"},
                "aligned address at offset 4");
}

#if defined(__GLIBCXX__)
struct Node {
    int val;
    const Node* next;
};

// As GCC's library stores them
void check_containers() {
    vector<int> numbers;
    numbers.reserve(4);
    numbers = {1, 2, 3};
    const int* begin = numbers.data();
    MemoryMap map;
    map.add("numbers", numbers);
    map.add_array("elements", begin, numbers.size(), numbers.capacity());
    check_equal(map.text(),
                "numbers: 24 bytes at " + address_of(&numbers) + "\n +0    " +
                    bytes_of(begin) + "   maybe -> elements +0\n +8    " +
                    bytes_of(begin + 3) + "   maybe -> elements +12\n +16   " +
                    bytes_of(begin + 4) +
                    "   maybe -> end of elements\n\n"
                    "elements: 16 bytes at " +
                    address_of(begin) +
                    ", 4 unused\n"
                    " +0   [01  00  00  00][02  00  00  00]  "
                    "[0] = 1, [1] = 2\n"
                    " +8   [03  00  00  00] ..  ..  ..  ..   [2] = 3\n",
                "vector");

    const string a = "short";
    MemoryMap text;
    text.add("a", a);
    auto rows = rows_of(text.text());
    check_equal(rows.starts_with(" +0    " + bytes_of(a.data()) +
                                 "   maybe -> a +16\n"
                                 " +8    05  00  00  00  00  00  00  00\n"
                                 " +16   73  68  6f  72  74  00"),
                true, "short string: " + rows);

    const Node tail{2, nullptr};
    const Node head{1, &tail};
    MemoryMap list;
    list.add(FIELDS(head, val, next));
    list.add(FIELDS(tail, val, next));
    check_equal(list.text(),
                "head: 16 bytes at " + address_of(&head) +
                    ", 4 padding\n"
                    " +0   [01  00  00  00] ..  ..  ..  ..   val = 1\n"
                    " +8   [" +
                    bytes_of(&tail) +
                    "]  next -> tail +0\n\n"
                    "tail: 16 bytes at " +
                    address_of(&tail) +
                    ", 4 padding\n"
                    " +0   [02  00  00  00] ..  ..  ..  ..   val = 2\n"
                    " +8   [00  00  00  00  00  00  00  00]  next = null\n",
                "list");
}
#else
void check_containers() {}
#endif

void self_check() {
    check_blocks();
    check_copies();
    check_fields();
    check_static_member();
    check_pointers();
    check_unusual_fields();
    check_unusual_arrays();
    check_containers();
}

auto main() -> int { return run_tests(self_check); }
