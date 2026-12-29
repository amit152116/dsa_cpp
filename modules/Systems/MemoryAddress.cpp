// Shows how structs, maps, vectors and strings use memory.
// Idea: draw the bytes of an object and of its heap memory, and see which
// pointer leads where.

#include "utils/logger.hpp"
#include "utils/memory_map.hpp"

#include <map>
#include <string>
#include <vector>

namespace {
struct Order {
    char side;
    double price;
    bool is_open;
    int count;
};

// The same fields, largest first
struct SortedOrder {
    double price;
    int count;
    char side;
    bool is_open;
};

void struct_memory() {
    print("A double must start at a multiple of 8, so the order of the fields");
    print("decides how many bytes are lost:\n");
    Order order{'B', 99.5, true, 3};
    SortedOrder sorted{99.5, 3, 'B', true};
    MemoryMap map;
    map.add(FIELDS(order, side, price, is_open, count));
    map.add(FIELDS(sorted, price, count, side, is_open));
    print(map.text());
}

void map_memory() {
    print(
        "A map keeps every entry in its own node on the heap. A short string");
    print(
        "lies inside of its object, so it needs no more memory. The three "
        "equal");
    print(
        "pointers in my_map lead to the node. In GCC's library, the entry "
        "lies");
    print("32 bytes behind the start of the node:\n");
    std::map<int, std::string> my_map;
    my_map[1] = "Hello, heap!";
    const auto& entry = *my_map.begin();
    MemoryMap map;
    map.add("my_map", my_map);
    map.add(FIELDS(entry, first, second));
    map.add("entry.second", entry.second);
    print(map.text());
}

void draw_vector(const std::vector<int>& numbers) {
    MemoryMap map;
    map.add("numbers", numbers);
    map.add_array("elements", numbers.data(), numbers.size(),
                  numbers.capacity());
    print(map.text());
}

void vector_memory() {
    print("A vector is three pointers: start, end of the elements, and end of");
    print("the memory. So its own size never depends on the elements:");
    print("sizeof(vector<int>):   ", sizeof(std::vector<int>));
    print("sizeof(vector<string>):", sizeof(std::vector<std::string>));
    print("\nHere the memory is full:\n");
    std::vector<int> numbers = {1, 2};
    draw_vector(numbers);

    print(
        "After push_back(3) the elements lie at a new address, with space for");
    print("more:\n");
    numbers.push_back(3);
    draw_vector(numbers);

    print("After push_back(4) they are still there:\n");
    numbers.push_back(4);
    draw_vector(numbers);
}

void draw_strings(const std::string& a, const std::string& b,
                  const std::string& text) {
    MemoryMap map;
    map.add("a", a);
    map.add("b", b);
    map.add_array("text", text.data(), text.size() + 1, text.capacity() + 1);
    print(map.text());
}

void move_memory() {
    print("A long string keeps its text on the heap, with a 0 at the end:\n");
    std::string a = "This string is too long for its object";
    std::string b;
    draw_strings(a, b, a);

    print(
        "b = std::move(a) moves only the pointer. The text stays where it is.");
    print("In GCC's library, a is empty afterwards:\n");
    b = std::move(a);
    draw_strings(a, b, b);  // NOLINT(bugprone-use-after-move)
}
}  // namespace

void demo() {
    struct_memory();
    map_memory();
    vector_memory();
    move_memory();
}

auto main() -> int {
    demo();
    return 0;
}
