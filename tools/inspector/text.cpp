// Lay out syntax spans before painting. Scrolling and wrapping use the same
// cell widths as list selection, including for non-ASCII string values.
#include "inspector/text.hpp"

#include <algorithm>
#include <cwchar>
#include <sstream>

namespace strix::browser {

static std::string take(std::string_view& source, int& width) {
    std::string text;
    std::mbstate_t state{};
    while (!source.empty()) {
        wchar_t glyph{};
        auto bytes = std::mbrtowc(&glyph, source.data(), source.size(), &state);
        if (bytes == 0 || bytes > source.size()) {
            state = {};
            bytes = 1;
            glyph = 0;
        }

#ifdef _WIN32
        const int size = glyph < 32 || glyph == 127 ? -1 : 1;
#else
        const int size = glyph < 32 ? -1 : ::wcwidth(glyph);
#endif
        if (size > width || (size < 0 && width < 1)) break;
        if (size < 0) text.push_back(' ');
        else text.append(source.substr(0, bytes));
        width -= size < 0 ? 1 : size;
        source.remove_prefix(bytes);
    }
    return text;
}

std::string fit(std::string_view text, int width) {
    auto part = take(text, width);
    if (width > 0) part.append(width, ' ');
    return part;
}

int Text::code(const Block& block, bool supplied, bool selected, bool wrap) {
    std::istringstream input(block.text);
    std::string source;
    bool header = true;
    int remaining = width;
    int row = 0;

    // Spend spare rows on the trace's separators. Evidence always refers
    // to the original source row, even when a gap is omitted on screen.
    const bool trace = report && !report->lines.empty();
    const int lines = trace ? static_cast<int>(std::count(block.text.begin(), block.text.end(), '\n')) : 0;
    int gapsToSkip = std::max(0, lines - height);

    while (std::getline(input, source)) {
        remaining = width;
        const auto emphasis = report ? report->emphasis(row++) : Emphasis::plain;
        if (source.empty() && gapsToSkip > 0) {
            --gapsToSkip;
            continue;
        }

        const bool marked = header && block.matches.has_value();
        const bool failed = marked && !*block.matches;
        bool first = true;
        highlight(world, supplied, source, [&](std::string_view piece, Tone tone) {
            if (marked && first && piece != "*" && piece.front() != ' ') {
                tone = failed ? Tone::error : Tone::pass;
                first = false;
            }

            const bool label = piece == "*" || piece == ":" || piece.front() == ' ';
            const bool path = emphasis == Emphasis::dependency;
            const bool cause = emphasis == Emphasis::failure;
            if (emphasis == Emphasis::skipped) tone = Tone::dim;
            if (!label && emphasis == Emphasis::passed) tone = Tone::pass;
            if (!label && cause) tone = Tone::error;
            if (!label && (path || emphasis == Emphasis::observed)) tone = Tone::accent;

            while (!piece.empty()) {
                const int x = column + width - remaining;
                const auto part = take(piece, remaining);
                if (!part.empty() && line >= scroll && line < scroll + height) {
                    paint(line - scroll + top, x, part, {tone, selected});
                }
                if (piece.empty()) break;
                if (!wrap) {
                    remaining = 0;
                    break;
                }
                ++line;
                remaining = width;
            }
        });
        if (selected && remaining > 0) {
            paint(line - scroll + top, column + width - remaining, std::string(remaining, ' '), {Tone::base, true});
        }
        header = false;
        ++line;
    }
    return column + width - remaining;
}

} // namespace strix::browser
