// Render the browser into a test buffer and send keys through its normal
// input path without changing the user's terminal.
#pragma once

#include "check.hpp"
#include "application/session/commands.hpp"
#include "inspector/view.hpp"
#include "inspection/reports/inspect.hpp"

namespace inspection_test {

using namespace strix;
using namespace strix::browser;

inline Model browserFor(World& world) {
    return Model(world, [&](std::ostream& out, const InstanceId& id) {
        inspect(out, world, id);
    });
}

inline void press(Model& model, const std::string& text) {
    for (const auto key : text) {
        check(!model.key(key, pageSize(model.mode, 24)), "unexpected quit");
    }
}

inline std::string frame(const Model& model, int width = 92, int height = 24) {
    std::vector<std::string> lines(height, std::string(width, ' '));
    draw(model, width, height, [&](int y, int x, const std::string& text, Style) {
        check(text.find('\033') == std::string::npos, "terminal control in authored text");
        check(x >= 0 && x + static_cast<int>(text.size()) <= width, "painted past edge");
        lines.at(y).replace(x, text.size(), text);
    });

    std::ostringstream out;
    for (const auto& line : lines) out << line << '\n';
    return out.str();
}

inline void includes(const std::string& source, const std::string& text) {
    check(source.find(text) != std::string::npos, "missing " + text + " in " + source);
}

inline void excludes(const std::string& source, const std::string& text) {
    check(source.find(text) == std::string::npos, "unexpected " + text + " in " + source);
}

} // namespace inspection_test
