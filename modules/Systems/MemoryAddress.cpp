// Shows how strings, vectors, maps and moves use memory.
// Idea: print sizes and addresses to see what lies inside an object and what is
// on the heap.

#include "utils/logger.hpp"

#include <map>
#include <string>
#include <vector>

namespace {
void map_memory() {
    // Create a local variable on the stack
    std::map<int, std::string> my_map;

    // Insert an element (allocated internally)
    my_map[1] = "Hello, heap!";

    // Show the address of the container itself
    print("Address of myMap (container object): ", static_cast<void*>(&my_map));
    print("Size of myMap (container object): ", sizeof(my_map));
    print("End Address of myMap (container object): ",
          static_cast<void*>(&my_map + 1));

    // Get an iterator to the first element
    auto it = my_map.begin();

    // Show address of key and value stored in the heap
    print("Address of key inside node:   ",
          static_cast<const void*>(&it->first));
    print("End Address of key inside node:   ",
          static_cast<const void*>(&it->first + 1));
    print("Address of value inside node: ",
          static_cast<const void*>(&it->second));
    print("End Address of value inside node:   ",
          static_cast<const void*>(&it->second + 1));
    print("=====================================");
}

void vector_memory() {
    std::vector<int> arr(2);
    print("Address of arr (container object): ", static_cast<void*>(&arr));
    print("sizeof(arr): ", sizeof(arr));
    print("container size: ", arr.size());
    print("capacity: ", arr.capacity());

    print("Address of first element: ", static_cast<void*>(arr.data()));

    for (int i = 0; i < arr.size(); i++) {
        print("Address of [", i,
              "] element in arr: ", static_cast<void*>(&arr[i]));
    }
    arr.push_back(3);
    arr.push_back(4);
    print("container size: ", arr.size());
    print("capacity: ", arr.capacity());
    for (int i = 0; i < arr.size(); i++) {
        print("Address of [", i,
              "] element in arr: ", static_cast<void*>(&arr[i]));
    }
    arr.push_back(5);
    print("container size: ", arr.size());
    print("capacity: ", arr.capacity());
    for (int i = 0; i < arr.size(); i++) {
        print("Address of [", i,
              "] element in arr: ", static_cast<void*>(&arr[i]));
    }
    arr.resize(8);
    print("container size: ", arr.size());
    print("capacity: ", arr.capacity());
    for (int i = 0; i < arr.size(); i++) {
        print("Address of [", i,
              "] element in arr: ", static_cast<void*>(&arr[i]));
    }

    print("=====================================");
}

void move_memory() {
    std::string a = "This is a very long string that exceeds SSO limit...";
    print(a);
    print("Address of a (container object): ", static_cast<void*>(&a));
    print("Address of first element in a: ", static_cast<void*>(a.data()));

    std::string b = std::move(a);
    print(a, b);
    print("Address of b (container object): ", static_cast<void*>(&b));
    print("Address of a (container object): ", static_cast<void*>(&a));
    print("Address of first element in a: ", static_cast<void*>(a.data()));
    print("Address of first element in b: ", static_cast<void*>(b.data()));
}
}  // namespace

void demo() {
    print("sizeof(std::map<int64_t,std::string>): ",
          sizeof(std::map<int64_t, std::string>));

    print("sizeof(std::string): ", sizeof(std::string));

    print("sizeof(double): ", sizeof(double));
    print("sizeof(std::vector<int>): ", sizeof(std::vector<int>));
    print("sizeof(std::vector<std::string>): ",
          sizeof(std::vector<std::string>));

    double* p = nullptr;
    print("sizeof(ptr): ", sizeof(p));
    print("=====================================");

    map_memory();
    vector_memory();
    move_memory();
}

auto main() -> int {
    demo();
    return 0;
}
