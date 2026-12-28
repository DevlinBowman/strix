// Fit colored source to terminal cells without splitting a character or
// leaking terminal control codes from authored data into the display.
#pragma once

#include "inspector/view.hpp"

namespace strix::browser {

std::string fit(std::string_view text, int width);

struct Text {
    const World& world;
    const Paint& paint;
    int column;
    int width;
    int height;
    int scroll = 0;
    int line = 0;
    int top = 3;
    const Report* report = nullptr;

    int code(const Block& block, bool supplied, bool selected = false, bool wrap = false);
};

} // namespace strix::browser
