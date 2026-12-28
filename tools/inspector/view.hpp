// Keep syntax color independent of focus and failed checks. The same styled
// fragments reach both curses and the headless layout tests.
#pragma once

#include "inspector/model.hpp"

#include <string_view>

namespace strix::browser {

enum class Tone {
    base, dim, accent, link, number, error, bar, logo, hint,
    definition, instance, action, filter, function, field, keyword,
    literal, boolean, operation, pass, count
};

struct Style {
    Tone tone;
    bool selected = false;
};

using Paint = std::function<void(int row, int column, const std::string& text, Style style)>;
using Token = std::function<void(std::string_view text, Tone tone)>;

inline int pageSize(Mode mode, int height) {
    return height - (mode == Mode::help || mode == Mode::result ? 3 : 5);
}

void highlight(const World& world, bool supplied, std::string_view line, const Token& token);
void drawFooter(const Model& model, const Display& selection, int width, int height,
                int last, const Paint& paint);
int draw(const Model& model, int width, int height, const Paint& paint);
void snapshot(std::ostream& out, const World& world, const InputLog* log = nullptr);

} // namespace strix::browser
