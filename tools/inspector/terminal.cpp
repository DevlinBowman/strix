// Keep native terminal state and key codes out of the browser. A pipe gets
// a plain index and interactive sessions restore the terminal on exit.
#include "inspector/terminal.hpp"
#include "terminal/output.hpp"
#include "inspector/view.hpp"

#include <algorithm>
#include <clocale>
#include <cstdlib>
#include <iostream>

#ifdef STRIX_CURSES
#include <curses.h>
#include <unistd.h>

namespace strix::browser {
namespace {

struct Color {
    short foreground;
    short background;
    short fallback;
    bool bold;
};

// Selection changes the background independently of each syntax color.
constexpr Color palette[] = {
    {253, 234, 7, false}, // base
    {246, 234, 7, false}, // dim
    {86, 234, 6, true},   // accent
    {117, 234, 6, true},  // type
    {222, 234, 3, false}, // number
    {210, 234, 1, true},  // error
    {253, 236, 7, true},  // bar
    {233, 86, 6, true},   // logo
    {153, 236, 6, false}, // hint
    {215, 234, 3, true},  // definition
    {80, 234, 6, true},   // instance
    {183, 234, 5, true},  // action
    {150, 234, 2, true},  // filter
    {177, 234, 5, true},  // function
    {153, 234, 7, false}, // field
    {212, 234, 5, false}, // clause or keyword
    {186, 234, 2, false}, // string
    {209, 234, 3, true},  // boolean
    {252, 234, 7, true},  // operator
    {84, 234, 2, true}    // passed check
};

constexpr int tones = static_cast<int>(Tone::count);
static_assert(std::size(palette) == tones);

struct Terminal {
    std::string locale = std::setlocale(LC_CTYPE, nullptr);
    SCREEN* screen = nullptr;

    Terminal() {
        std::setlocale(LC_CTYPE, "");
        screen = newterm(nullptr, stdout, stdin);
        if (!screen) return;

        raw();
        noecho();
        keypad(stdscr, true);
        curs_set(0);
#ifdef NCURSES_VERSION
        set_escdelay(40);
#endif
        if (has_colors()) start_color();
        for (short i = 0; i < tones; ++i) {
            const auto& style = palette[i];
            if (COLORS >= 256) {
                init_pair(i + 1, style.foreground, style.background);
                init_pair(i + 1 + tones, style.foreground, 237);
            } else if (COLORS >= 8) {
                init_pair(i + 1, style.fallback, 0);
            }
        }
        if (COLORS >= 8) wbkgdset(stdscr, COLOR_PAIR(1) | ' ');
    }

    ~Terminal() {
        if (screen) {
            endwin();
            delscreen(screen);
        }
        std::setlocale(LC_CTYPE, locale.c_str());
    }
};

void paint(int row, int column, const std::string& text, Style style) {
    const auto index = static_cast<int>(style.tone);
    int attributes = palette[index].bold ? A_BOLD : A_NORMAL;
    const int pair = index + 1 + (style.selected && COLORS >= 256 ? tones : 0);
    if (COLORS >= 8) attributes |= COLOR_PAIR(pair);
    if (COLORS < 256 && (style.tone == Tone::logo || style.selected)) attributes |= A_REVERSE;

    wattrset(stdscr, attributes);
    mvwaddnstr(stdscr, row, column, text.c_str(), static_cast<int>(text.size()));
}

int translate(int code) {
    switch (code) {
    case KEY_UP: return up;
    case KEY_DOWN: return down;
    case KEY_LEFT: return left;
    case KEY_RIGHT: return right;
    case KEY_HOME: return home;
    case KEY_END: return end;
    case KEY_NPAGE: return pageDown;
    case KEY_PPAGE: return pageUp;
    case KEY_BTAB: return backTab;
    case KEY_ENTER: return '\n';
    case KEY_BACKSPACE: return 127;
    default: return code < 256 ? code : -1;
    }
}

} // namespace
} // namespace strix::browser
#endif

namespace strix {

void browse(World& world, const ShowInstance& show, std::shared_ptr<InputLog> log, const Report& opening) {
#ifdef STRIX_CURSES
    const auto* term = std::getenv("TERM");
    if (isatty(STDIN_FILENO) && isatty(STDOUT_FILENO) && term && std::string(term) != "dumb") {
        std::cout.flush();
        browser::Terminal terminal;
        if (terminal.screen) {
            browser::Model model(world, show, log);
            if (!opening.text.empty()) model.read(opening, browser::Mode::result);

            while (true) {
                const int height = getmaxy(stdscr);
                const int width = getmaxx(stdscr);
                werase(stdscr);
                const int last = browser::draw(model, width, height, browser::paint);
                wrefresh(stdscr);

                const int code = wgetch(stdscr);
                if (code == ERR || code == 3) break;
                if (height < 10 || width < 40) {
                    if (code == 'q') break;
                    continue;
                }

                const int key = browser::translate(code);
                if (key >= 0 && model.key(key, browser::pageSize(model.mode, height), last)) break;
            }
            return;
        }
    }
#else
    (void)show;
#endif
    printReport(opening);
    browser::snapshot(std::cout, world, log.get());
}

} // namespace strix
