// Share World spacing between the terminal and snapshots. Separators occupy
// screen lines without becoming selectable records or changing source notation.
#pragma once

#include "inspector/model.hpp"

#include <algorithm>
#include <cstdlib>

namespace strix::browser {

struct ListLayout {
    const inspection::Links& rows;
    bool tree;

    int gap(int index) const {
        return tree && index > 0 && rows[index].depth == 0 ? 1 : 0;
    }

    std::string heading(int index, std::string text, int width = 0) const {
        if (!tree) return text;

        const auto name = text.find_first_not_of("*:;^@ ");
        if (name == std::string::npos || name == 0) return text;

        int depth = rows[index].depth;
        if (width) depth = std::min(depth, std::max(3, width - 16));

        const auto column = static_cast<std::size_t>(3 + depth);
        if (name < column) text.insert(name, column - name, ' ');
        return text;
    }

    int move(int index, int lines) const {
        const int step = lines < 0 ? -1 : 1;
        int remaining = std::abs(lines);
        while (remaining > 0) {
            const int next = index + step;
            if (next < 0 || next >= static_cast<int>(rows.size())) break;

            remaining -= 1 + gap(std::max(index, next));
            if (remaining < 0) break;
            index = next;
        }
        return index;
    }

    int start(int selected, int height) const {
        const int bottom = move(selected, (height - 1) / 2);
        return move(bottom, 1 - height);
    }
};

inline ListLayout listLayout(const Model& model) {
    return {model.rows, model.cursor.tree()};
}

} // namespace strix::browser
