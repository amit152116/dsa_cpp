#pragma once

// Internals of utils/player.hpp. Include that file instead.

#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace player_detail {

struct WindowSize {
    int columns;
    int rows;
};

inline auto window_size() -> WindowSize {
    winsize size{};
    bool known = ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
                 size.ws_col > 0 && size.ws_row > 0;
    return known ? WindowSize{size.ws_col, size.ws_row} : WindowSize{80, 24};
}

inline auto is_interactive() -> bool {
    return isatty(STDIN_FILENO) == 1 && isatty(STDOUT_FILENO) == 1;
}

inline void write(std::string_view text) {
    std::fwrite(text.data(), 1, text.size(), stdout);
    std::fflush(stdout);
}

// Characters, not bytes: skips the UTF-8 continuation bytes
inline auto count_characters(std::string_view text) -> int {
    return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0U) != 0x80U;
    }));
}

// Cuts a line after `width` characters. A UTF-8 character is never split.
inline auto clip(std::string_view line, int width) -> std::string {
    int characters = 0;
    for (size_t i = 0; i < line.size(); i++) {
        bool continues = (static_cast<unsigned char>(line[i]) & 0xC0U) == 0x80U;
        if (!continues && ++characters > width) {
            return std::string(line.substr(0, i));
        }
    }
    return std::string(line);
}

// Joins a header and rows to a frame, each line cut to `width` characters.
// `height` is the most lines, header included. If there are more, only the rows
// around the marked one are kept. 0 means no limit.
// A second line, if given, stays below the header, but only from height 3 on.
inline auto fit(std::string_view header, const std::vector<std::string>& rows,
                size_t marked, int width, int height,
                std::string_view second_line = "") -> std::string {
    std::string text = clip(header, width) + "\n";
    size_t used = 1;
    if (!second_line.empty() && (height == 0 || height >= 3)) {
        text += clip(second_line, width) + "\n";
        used = 2;
    }
    size_t first = 0;
    size_t shown = rows.size();
    if (height > 0) {
        shown = std::min(shown, static_cast<size_t>(height) - used);
        first = marked - std::min(marked, shown / 2);
        first = std::min(first, rows.size() - shown);
    }
    for (size_t i = first; i < first + shown; i++) {
        text += clip(rows[i], width) + "\n";
    }
    return text;
}

struct FrameSize {
    int width;
    int height;
};

// The largest frame for the output. The player needs one line for the key help.
inline auto frame_size() -> FrameSize {
    if (isatty(STDOUT_FILENO) != 1) { return {120, 0}; }
    const auto window = window_size();
    return {window.columns, std::max(1, window.rows - 1)};
}

// Uses the terminal's second screen and reads single keys while it lives.
// The destructor puts everything back.
class Screen {
  public:

    Screen() {
        std::fflush(stdout);
        tcgetattr(STDIN_FILENO, &old_mode_);
        termios mode = old_mode_;
        // Without ISIG, Ctrl-C arrives as a key. So there is time to clean up.
        mode.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | ISIG);
        mode.c_cc[VMIN] = 1;
        mode.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSADRAIN, &mode);
        write("\x1b[?1049h\x1b[?25l");  // second screen, hide the cursor
    }

    ~Screen() {
        write("\x1b[?25h\x1b[?1049l");
        tcsetattr(STDIN_FILENO, TCSADRAIN, &old_mode_);
    }

    Screen(const Screen&) = delete;
    auto operator=(const Screen&) -> Screen& = delete;

  private:

    termios old_mode_{};
};

enum class Key : std::uint8_t {
    NONE,
    NEXT,
    BACK,
    FIRST,
    LAST,
    PLAY,
    QUIT,
    INTERRUPT
};

// Removes one key from the front of `pending`. Returns false if there is no
// complete key yet.
inline auto take_key(std::string& pending, Key& key) -> bool {
    key = Key::NONE;
    if (pending.empty()) { return false; }

    size_t length = 1;
    if (pending[0] == '\x1b') {
        if (pending.size() < 2) { return false; }
        if (pending[1] == '[' || pending[1] == 'O') {
            // A key code: parameters, then a final character from @ to ~
            length = 2;
            while (length < pending.size() && pending[length] >= ' ' &&
                   pending[length] < '@') {
                length++;
            }
            if (length == pending.size()) { return false; }
            // Leave anything else, such as Ctrl-C, as the next key
            if (pending[length] >= '@') { length++; }
        }
        // Otherwise it was the Esc key alone, which does nothing
    }
    const std::string code = pending.substr(0, length);
    pending.erase(0, length);

    static const std::pair<std::string_view, Key> keys[] = {
        {"\x1b[C",  Key::NEXT     },
        {"\x1bOC",  Key::NEXT     },
        {"n",       Key::NEXT     },
        {"\x1b[D",  Key::BACK     },
        {"\x1bOD",  Key::BACK     },
        {"p",       Key::BACK     },
        {"\x1b[H",  Key::FIRST    },
        {"\x1bOH",  Key::FIRST    },
        {"\x1b[1~", Key::FIRST    },
        {"\x1b[F",  Key::LAST     },
        {"\x1bOF",  Key::LAST     },
        {"\x1b[4~", Key::LAST     },
        {" ",       Key::PLAY     },
        {"q",       Key::QUIT     },
        {"\x03",    Key::INTERRUPT}
    };
    for (const auto& [text, meaning] : keys) {
        if (code == text) { key = meaning; }
    }
    return true;
}

// Shows the frames until the user quits. Returns true after Ctrl-C.
inline auto run(size_t steps,
                const std::function<std::string(size_t)>& render) -> bool {
    const Screen screen;
    const int autoplay_ms = 200;
    size_t current = 0;
    bool playing = false;
    std::string pending;  // bytes of keys that are not handled yet

    while (true) {
        const auto window = window_size();
        std::string text = "\x1b[H\x1b[2J" + render(current);
        if (window.rows > 1) {
            text += clip(" → next   ← back   space autoplay   q quit",
                         window.columns);
        } else if (text.ends_with('\n')) {
            text.pop_back();
        }
        write(text);

        pollfd input{STDIN_FILENO, POLLIN, 0};
        const int ready = poll(&input, 1, playing ? autoplay_ms : -1);
        if (ready < 0 && errno == EINTR) { continue; }
        if (ready < 0) { return false; }
        if (ready == 0) {
            if (current < steps) { current++; }
            playing = current < steps;
            continue;
        }

        char bytes[256];
        const ssize_t count = read(STDIN_FILENO, bytes, sizeof(bytes));
        if (count < 0 && errno == EINTR) { continue; }
        if (count <= 0) { return false; }  // end of input
        pending.append(bytes, static_cast<size_t>(count));

        Key key{};
        while (take_key(pending, key)) {
            playing = key == Key::PLAY && !playing && current < steps;
            switch (key) {
                case Key::NEXT:
                    if (current < steps) { current++; }
                    break;
                case Key::BACK:
                    if (current > 0) { current--; }
                    break;
                case Key::FIRST    : current = 0; break;
                case Key::LAST     : current = steps; break;
                case Key::QUIT     : return false;
                case Key::INTERRUPT: return true;
                case Key::PLAY     :
                case Key::NONE     : break;
            }
        }
    }
}

}  // namespace player_detail
