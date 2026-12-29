#pragma once

#include "utils/detail/memory_map_impl.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// -----------------------------------------------------------------------------
// Pictures of how objects lie in memory
// -----------------------------------------------------------------------------
// Usage: list the fields of an object, or add it without a list.
//     Order order{'B', 99.5, true, 3};
//     MemoryMap map;
//     map.add(FIELDS(order, side, price, is_open, count));  // 1 to 16 fields
//     map.add("numbers", numbers);                          // any object
//     map.add_array("elements", numbers.data(), numbers.size(),
//                   numbers.capacity());                    // capacity
//                   optional
//     print(map.text());
//
// Every row shows 8 bytes as hex digits, in memory order. [ ] is one field or
// element, and .. is padding or unused capacity:
//     order: 24 bytes at 0x7ffc1dd59430, 10 padding, 16 bytes if sorted by ...
//      +0   [42] ..  ..  ..  ..  ..  ..  ..   side = 'B'
//      +8   [00  00  00  00  00  e0  58  40]  price = 99.5
//
// A listed pointer shows where it leads: next -> tail +0. Without a list, only
// the bytes are known. "maybe -> elements +0" means that they hold an address
// of that block. A number can look the same by coincidence.
//
// All bytes are copied when they are added, so the object may change or die
// afterwards. Use a new MemoryMap for every moment, for example before and
// after a push_back: a freed address can be used again.
//
// "some fields may be missing in FIELDS" means that a gap is too large for
// padding. Smaller missing fields are not noticed.
// -----------------------------------------------------------------------------

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define FIELDS(object, ...)         \
    memory_detail::describe(        \
        #object, object __VA_OPT__( \
                     MEMORY_MAP_EXPAND(MEMORY_MAP_EACH(object, __VA_ARGS__))))

class MemoryMap {
  public:

    // The result of FIELDS(object, a, b)
    void add(memory_detail::Block block) {
        blocks_.push_back(std::move(block));
    }

    template <typename T>
    void add(std::string name, const T& object) {
        auto block = memory_detail::make_block(
            std::move(name), memory_detail::BlockKind::OBJECT,
            std::addressof(object), sizeof(T), sizeof(T));
        memory_detail::copy_bytes(block, 0, block.size);
        blocks_.push_back(std::move(block));
    }

    template <typename T>
    void add_array(std::string name, const T* pointer, size_t size) {
        add_array(std::move(name), pointer, size, size);
    }

    // The elements from size to capacity are not read
    template <typename T>
    void add_array(std::string name, const T* pointer, size_t size,
                   size_t capacity) {
        if (size > capacity || (!pointer && capacity > 0)) {
            throw std::invalid_argument(
                "MemoryMap: " + name +
                (pointer ? " has more elements than capacity" : " is null"));
        }
        if (capacity > std::numeric_limits<size_t>::max() / sizeof(T)) {
            throw std::invalid_argument("MemoryMap: the capacity of " + name +
                                        " is too large");
        }
        auto block = memory_detail::make_block(
            std::move(name), memory_detail::BlockKind::ARRAY, pointer,
            capacity * sizeof(T), size * sizeof(T));
        memory_detail::copy_bytes(block, 0, size * sizeof(T));

        if constexpr (std::is_same_v<std::remove_cv_t<T>, char>) {
            // One text without a name, so without brackets
            memory_detail::Field field;
            field.size = size;
            field.is_text = true;
            if (size > 0) { block.fields.push_back(std::move(field)); }
        } else {
            // Only the elements that fit into the picture
            const size_t shown =
                memory_detail::kRowSize * memory_detail::kMaxRows / sizeof(T);
            for (size_t i = 0; i < std::min(size, shown + 1); i++) {
                memory_detail::Field field;
                field.name = fmt::format("[{}]", i);
                field.offset = i * sizeof(T);
                field.size = sizeof(T);
                memory_detail::read_value<std::remove_cv_t<T>>(
                    field, block.bytes.data() + field.offset);
                block.fields.push_back(std::move(field));
            }
        }
        blocks_.push_back(std::move(block));
    }

    // All blocks in the order they were added, with an empty line in between
    [[nodiscard]] auto text() const -> std::string {
        std::string result;
        for (const auto& block : blocks_) {
            if (!result.empty()) { result += "\n"; }
            result += memory_detail::block_text(blocks_, block);
        }
        return result;
    }

  private:

    std::vector<memory_detail::Block> blocks_;
};
