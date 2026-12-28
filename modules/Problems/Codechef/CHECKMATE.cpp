// Decides whether two rooks can give checkmate to a king.
// Idea: the king must stand at a border. One rook guards the line next to it,
// and both rooks must be out of reach of the king.
// Time: O(1) per test, space: O(1)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

using Square = pair<int, int>;  // {row, column}, from 1 to 8

auto is_checkmate(Square king, Square a, Square b) -> bool {
    // The king at row 8 or 1, then at column 8 or 1
    for (auto [border, next] : {pair(8, 7), pair(1, 2)}) {
        if (king.first == border && (a.first == next || b.first == next) &&
            a.second != b.second && abs(king.second - a.second) > 1 &&
            abs(king.second - b.second) > 1) {
            return true;
        }
        if (king.second == border && (a.second == next || b.second == next) &&
            a.first != b.first && abs(king.first - a.first) > 1 &&
            abs(king.first - b.first) > 1) {
            return true;
        }
    }
    return false;
}

void self_check() {
    check_equal(is_checkmate({8, 4}, {7, 1}, {5, 8}), true, "king at row 8");
    check_equal(is_checkmate({4, 1}, {1, 2}, {8, 5}), true, "king at column 1");
    check_equal(is_checkmate({4, 4}, {7, 1}, {5, 8}), false, "king inside");
    check_equal(is_checkmate({8, 4}, {6, 1}, {5, 8}), false, "row 7 is free");
    check_equal(is_checkmate({8, 4}, {7, 3}, {5, 8}), false, "rook in reach");
    check_equal(is_checkmate({8, 4}, {7, 1}, {5, 1}), false, "same column");

    // Swapping the rooks, or mirroring the board, changes nothing
    mt19937 generator(42);
    auto square = [&] {
        return Square(1 + generator() % 8, 1 + generator() % 8);
    };
    auto flip = [](Square s) { return Square(9 - s.first, s.second); };
    auto turn = [](Square s) { return Square(s.second, s.first); };
    for (int i = 0; i < 20000; i++) {
        Square king = square();
        Square a = square();
        Square b = square();
        bool result = is_checkmate(king, a, b);
        auto name = fmt::format("king {}, rooks {} {}", king, a, b);
        check_equal(is_checkmate(king, b, a), result, "swapped: " + name);
        check_equal(is_checkmate(flip(king), flip(a), flip(b)), result,
                    "flipped: " + name);
        check_equal(is_checkmate(turn(king), turn(a), turn(b)), result,
                    "turned: " + name);
    }
}

void demo() {
    int t = input<int>();
    while (t--) {
        Square king;
        Square a;
        Square b;
        input_to(king.first, king.second);
        input_to(a.first, a.second);
        input_to(b.first, b.second);
        print(is_checkmate(king, a, b) ? "YES" : "No");
    }
}

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
