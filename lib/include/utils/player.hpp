#pragma once

#include "utils/detail/player_impl.hpp"

#include <csignal>
#include <cstddef>
#include <functional>
#include <string>

// -----------------------------------------------------------------------------
// Stepping through text frames in the terminal
// -----------------------------------------------------------------------------
// Usage:
//     play(10, [](size_t k) { return fmt::format("step {}\n", k); });
//
// Shows the frames 0 to steps. render(k) returns the text of frame k. Its lines
// must fit into the window, and the last window line is used for the key help.
//
// Keys: right or n next, left or p back, Home first, End last, space starts and
// stops autoplay, q quits. Then the last frame stays on the screen.
//
// If input or output is not a terminal, it only prints the last frame.
// -----------------------------------------------------------------------------
inline void play(size_t steps,
                 const std::function<std::string(size_t)>& render) {
    bool interrupted = false;
    try {
        interrupted = player_detail::is_interactive() &&
                      player_detail::run(steps, render);
    } catch (...) {
        // Without any handler, the program would end before run() restores the
        // terminal
        throw;
    }
    if (interrupted) {
        // The terminal is restored now. Stop like after a normal Ctrl-C, which
        // also reaches the script that started the program.
        kill(0, SIGINT);
        return;
    }
    player_detail::write(render(steps));
}
