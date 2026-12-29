#pragma once

// Internals of utils/memory_map.hpp. Include that file instead.

#include <fmt/format.h>
#include <fmt/ranges.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace memory_detail {

inline constexpr size_t kRowSize = 8;
inline constexpr size_t kMaxRows = 16;

// A field of an object or an element of an array
struct Field {
    std::string name;
    size_t offset = 0;
    size_t size = 0;
    size_t alignment = 1;
    std::string value;     // " = 3", empty for types without a simple value
    bool is_text = false;  // an array of char
    std::uintptr_t target = 0;
    bool is_pointer = false;
};

enum class BlockKind : std::uint8_t { OBJECT, FIELDS, ARRAY };

// A copy of a piece of memory
struct Block {
    std::string name;
    BlockKind kind{};
    std::uintptr_t address = 0;
    size_t size = 0;
    size_t alignment = 1;
    std::vector<unsigned char> bytes;  // without the unused capacity
    std::vector<bool> is_read;
    bool is_flat = true;  // no nested fields and no base class
    std::vector<Field> fields;

    [[nodiscard]] auto end() const -> std::uintptr_t { return address + size; }

    [[nodiscard]] auto contains(std::uintptr_t other) const -> bool {
        return other >= address && other < end();
    }
};

inline auto address_of(const volatile void* pointer) -> std::uintptr_t {
    return reinterpret_cast<std::uintptr_t>(pointer);
}

inline auto count_text(size_t count, const char* word) -> std::string {
    return fmt::format("{} {}{}", count, word, count == 1 ? "" : "s");
}

inline auto is_printable(unsigned char symbol) -> bool {
    return symbol >= ' ' && symbol <= '~';
}

inline void copy_bytes(Block& block, size_t offset, size_t size) {
    if (size == 0) { return; }
    std::memcpy(block.bytes.data() + offset,
                reinterpret_cast<const void*>(block.address + offset), size);
    std::fill_n(block.is_read.begin() + static_cast<std::ptrdiff_t>(offset),
                size, true);
}

template <typename T>
auto make_block(std::string name, BlockKind kind, const T* pointer, size_t size,
                size_t stored_size) -> Block {
    Block block;
    block.name = std::move(name);
    block.kind = kind;
    block.address = memory_detail::address_of(pointer);
    block.size = size;
    block.alignment = alignof(T);
    block.bytes.resize(stored_size);
    block.is_read.resize(stored_size);
    return block;
}

// Sets the value of a field from its copied bytes
template <typename T>
void read_value(Field& field, const unsigned char* bytes) {
    if constexpr (std::is_same_v<std::remove_cv_t<std::remove_extent_t<T>>,
                                 char> &&
                  std::is_array_v<T>) {
        field.is_text = true;
    } else if constexpr (std::is_pointer_v<T>) {
        field.is_pointer = true;
        std::memcpy(&field.target, bytes, sizeof(field.target));
    } else if constexpr (std::is_same_v<T, bool>) {
        field.value = *bytes != 0 ? " = true" : " = false";
    } else if constexpr (std::is_same_v<T, char>) {
        field.value = is_printable(*bytes)
                        ? fmt::format(" = '{}'", static_cast<char>(*bytes))
                        : fmt::format(" = {}", int{static_cast<char>(*bytes)});
    } else if constexpr (std::is_enum_v<T>) {
        read_value<std::underlying_type_t<T>>(field, bytes);
    } else if constexpr (std::is_arithmetic_v<T>) {
        T value{};
        std::memcpy(&value, bytes, sizeof(T));
        field.value = fmt::format(" = {}", +value);
    }
}

// ---------------------------------- FIELDS -----------------------------------

template <typename T>
struct Member {
    const char* name;
    std::uintptr_t address;
    size_t alignment;
};

template <typename T>
void add_field(Block& block, const Member<T>& member) {
    // A reference or a static member lies somewhere else
    if (member.address < block.address ||
        member.address + sizeof(T) > block.end()) {
        throw std::invalid_argument(
            fmt::format("FIELDS: {} lies outside of {}. It is a reference or "
                        "static, or the "
                        "object is a temporary",
                        member.name, block.name));
    }
    Field field;
    field.name = member.name;
    field.offset = member.address - block.address;
    field.size = sizeof(T);
    // 0 for an empty field with [[no_unique_address]]
    field.alignment = std::max<size_t>(member.alignment, 1);
    copy_bytes(block, field.offset, field.size);
    read_value<T>(field, block.bytes.data() + field.offset);
    block.fields.push_back(std::move(field));
}

template <typename Object, typename... Ts>
auto describe(const char* name, const Object& object,
              const Member<Ts>&... members) -> Block {
    static_assert(sizeof...(Ts) >= 1 && sizeof...(Ts) <= 16,
                  "FIELDS takes 1 to 16 fields");
    auto block = make_block(name, BlockKind::FIELDS, std::addressof(object),
                            sizeof(Object), sizeof(Object));
    (add_field(block, members), ...);
    std::stable_sort(
        block.fields.begin(), block.fields.end(),
        [](const Field& a, const Field& b) { return a.offset < b.offset; });
    block.is_flat =
        std::is_standard_layout_v<Object> &&
        std::none_of(
            block.fields.begin(), block.fields.end(), [](const Field& field) {
                return field.name.find_first_of(".[>") != std::string::npos;
            });
    return block;
}

// ---------------------------------- Drawing ----------------------------------

// Bytes that belong to no field, or what looks like missing fields
inline auto padding_text(const Block& block) -> std::string {
    auto fields = block.fields;  // in the order of the bytes
    size_t end = 0;
    size_t padding = 0;
    bool is_missing = false;
    bool is_overlapping = false;
    for (const auto& field : fields) {
        const size_t gap = field.offset - std::min(end, field.offset);
        padding += gap;
        // A compiler never leaves more than it needs for the alignment. In
        // front of a nested field, that is the alignment of the struct around
        // it.
        is_missing = is_missing ||
                     gap >= (block.is_flat ? field.alignment : block.alignment);
        is_overlapping = is_overlapping || field.offset < end;
        end = std::max(end, field.offset + field.size);
    }
    padding += block.size - end;
    if (is_missing || block.size - end >= block.alignment) {
        return ", some fields may be missing in FIELDS";
    }
    if (padding == 0) { return ""; }
    auto text = fmt::format(", {} padding", padding);

    // Only the fields of the object itself can be sorted
    if (!block.is_flat || is_overlapping) { return text; }

    // The size with the largest alignment first
    std::stable_sort(fields.begin(), fields.end(),
                     [](const Field& a, const Field& b) {
                         return a.alignment > b.alignment;
                     });
    auto round_up = [](size_t size, size_t alignment) {
        return (size + alignment - 1) / alignment * alignment;
    };
    size_t sorted_size = 0;
    for (const auto& field : fields) {
        sorted_size = round_up(sorted_size, field.alignment) + field.size;
    }
    sorted_size = round_up(sorted_size, block.alignment);
    if (sorted_size < block.size) {
        text += fmt::format(", {} bytes if sorted by alignment", sorted_size);
    }
    return text;
}

// "name +offset", or empty if the address leads to no block. The smallest block
// wins, then the first one. The end of a block counts only if no block contains
// the address.
inline auto target_text(const std::vector<Block>& blocks,
                        std::uintptr_t address) -> std::string {
    const Block* inside = nullptr;
    const Block* ending = nullptr;
    for (const auto& block : blocks) {
        if (block.contains(address)) {
            if (!inside || block.size < inside->size) { inside = &block; }
        } else if (block.size > 0 && block.end() == address) {
            if (!ending || block.size < ending->size) { ending = &block; }
        }
    }
    if (inside) {
        return fmt::format("{} +{}", inside->name, address - inside->address);
    }
    return ending ? "end of " + ending->name : "";
}

// The characters of one row, without zeros at the end
inline auto quoted(const Block& block, size_t begin,
                   size_t end) -> std::string {
    while (end > begin && block.bytes[end - 1] == 0) {
        end--;
    }
    if (begin == end) { return ""; }
    std::string text = "\"";
    for (size_t i = begin; i < end; i++) {
        text += is_printable(block.bytes[i]) ? static_cast<char>(block.bytes[i])
                                             : '.';
    }
    return text + "\"";
}

// What a field shows in the row from `begin` to `end`, empty for nothing
inline auto field_note(const std::vector<Block>& blocks, const Block& block,
                       const Field& field, size_t begin,
                       size_t end) -> std::string {
    const bool starts_here = field.offset >= begin && field.offset < end;
    if (field.is_text) {
        const size_t field_end = field.offset + field.size;
        if (field_end <= begin || field.offset >= end) { return ""; }
        const auto text = quoted(block, std::max(begin, field.offset),
                                 std::min(end, field_end));
        if (!starts_here || field.name.empty()) { return text; }
        return field.name + (text.empty() ? "" : " = " + text);
    }
    if (!starts_here) { return ""; }
    if (!field.is_pointer) { return field.name + field.value; }
    if (field.target == 0) { return field.name + " = null"; }
    const auto target = target_text(blocks, field.target);
    return field.name + " -> " +
           (target.empty() ? fmt::format("{:#x}", field.target) : target);
}

// The addresses that the bytes of an object without a list may hold
inline auto guess_notes(const std::vector<Block>& blocks, const Block& block,
                        size_t begin, size_t end) -> std::vector<std::string> {
    std::vector<std::string> notes;
    for (size_t i = begin; i < end; i++) {
        std::uintptr_t word = 0;
        if ((block.address + i) % sizeof(word) != 0 ||
            i + sizeof(word) > block.size) {
            continue;
        }
        std::memcpy(&word, block.bytes.data() + i, sizeof(word));
        if (word == 0) { continue; }
        const auto target = target_text(blocks, word);
        if (!target.empty()) { notes.push_back("maybe -> " + target); }
    }
    return notes;
}

inline auto row_text(const std::vector<Block>& blocks, const Block& block,
                     size_t begin) -> std::string {
    const size_t end = std::min(begin + kRowSize, block.size);
    std::string opening(kRowSize, ' ');
    std::string closing(kRowSize, ' ');
    std::vector<std::string> notes;
    for (const auto& field : block.fields) {
        const size_t last = field.offset + field.size - 1;
        const bool has_marks = !field.name.empty();
        if (has_marks && field.offset >= begin && field.offset < end) {
            opening[field.offset - begin] = '[';
        }
        if (has_marks && last >= begin && last < end) {
            closing[last - begin] = ']';
        }
        auto note = field_note(blocks, block, field, begin, end);
        if (!note.empty()) { notes.push_back(std::move(note)); }
    }
    if (block.kind == BlockKind::OBJECT) {
        notes = guess_notes(blocks, block, begin, end);
    }

    auto row = fmt::format(" +{:<4}", begin);
    for (size_t i = begin; i < begin + kRowSize; i++) {
        if (i >= end) {
            row += "    ";
        } else if (i >= block.is_read.size() || !block.is_read[i]) {
            row += " .. ";
        } else {
            row += fmt::format("{}{:02x}{}", opening[i - begin], block.bytes[i],
                               closing[i - begin]);
        }
    }
    row += fmt::format("  {}", fmt::join(notes, ", "));
    row.erase(row.find_last_not_of(' ') + 1);
    return row + "\n";
}

inline auto block_text(const std::vector<Block>& blocks,
                       const Block& block) -> std::string {
    auto text =
        fmt::format("{}: {}", block.name, count_text(block.size, "byte"));
    if (block.size == 0) { return text + "\n"; }
    text += fmt::format(" at {:#x}", block.address);
    if (block.kind == BlockKind::FIELDS) { text += padding_text(block); }
    if (block.kind == BlockKind::ARRAY) {
        const size_t unused = block.size - block.bytes.size();
        if (unused > 0) { text += fmt::format(", {} unused", unused); }
    }
    text += "\n";

    const size_t rows = (block.size + kRowSize - 1) / kRowSize;
    for (size_t row = 0; row < std::min(rows, kMaxRows); row++) {
        text += row_text(blocks, block, row * kRowSize);
    }
    if (rows > kMaxRows) {
        text +=
            fmt::format(" ... {}\n", count_text(rows - kMaxRows, "more row"));
    }
    return text;
}

}  // namespace memory_detail

// ------------------------------- Macro parts ---------------------------------

// Calls MEMORY_MAP_FIELD for every name. The levels allow for more than 16
// names, so that too many reach the static_assert in describe().
#define MEMORY_MAP_PARENS ()
#define MEMORY_MAP_EXPAND(...) \
    MEMORY_MAP_EXPAND2(MEMORY_MAP_EXPAND2(MEMORY_MAP_EXPAND2(__VA_ARGS__)))
#define MEMORY_MAP_EXPAND2(...) \
    MEMORY_MAP_EXPAND1(MEMORY_MAP_EXPAND1(MEMORY_MAP_EXPAND1(__VA_ARGS__)))
#define MEMORY_MAP_EXPAND1(...) \
    MEMORY_MAP_EXPAND0(MEMORY_MAP_EXPAND0(MEMORY_MAP_EXPAND0(__VA_ARGS__)))
#define MEMORY_MAP_EXPAND0(...) __VA_ARGS__
#define MEMORY_MAP_EACH(object, field, ...) \
    , MEMORY_MAP_FIELD(object, field)       \
          __VA_OPT__(MEMORY_MAP_AGAIN MEMORY_MAP_PARENS(object, __VA_ARGS__))
#define MEMORY_MAP_AGAIN() MEMORY_MAP_EACH

// The alignment of the member, so also with alignas. alignof takes only types.
#define MEMORY_MAP_FIELD(object, field)                                    \
    memory_detail::Member<std::remove_cvref_t<decltype((object).field)>> { \
        #field,                                                            \
            memory_detail::address_of(                                     \
                &reinterpret_cast<const volatile char&>((object).field)),  \
            __alignof__((object).field)                                    \
    }
