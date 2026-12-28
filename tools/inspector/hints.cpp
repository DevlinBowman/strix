// Show the controls for the current list, report or prompt. Keep navigation
// distinct from inspecting a row and from authorizing a change.
#include "inspector/text.hpp"

#include <algorithm>

namespace strix::browser {

static void choices(const Model& model, int width, int height, const Paint& paint) {
    const auto& menu = model.hints;
    const auto count = static_cast<int>(menu.items.size());
    const int visible = std::min({count, 5, height - 6});
    const int start = std::clamp(model.choice - visible / 2, 0, count - visible);
    if (!count && !menu.hint.empty()) {
        paint(height - 3, 0, fit("  " + menu.hint, width), {Tone::hint});
    }

    for (int i = 0; i < visible; ++i) {
        const auto& option = menu.items[start + i];
        const bool selected = model.choice == start + i;
        const int row = height - 2 - visible + i;
        const auto word = "  " + option.word;
        const int split = std::min(width, std::max(width / 3, static_cast<int>(word.size()) + 2));
        paint(row, 0, fit(word, split), {selected ? Tone::accent : Tone::bar, selected});
        if (split < width) paint(row, split, fit(option.detail, width - split), {Tone::hint, selected});
    }
}

static void drawPrompt(const Model& model, int width, int height, const Paint& paint) {
    choices(model, width, height, paint);
    auto line = "> " + model.inputLine();
    const auto space = static_cast<std::size_t>(width - 3);
    if (line.size() > space) line.erase(0, line.size() - space);
    Text command{model.live(), paint, 1, width - 2, 1};
    command.top = height - 2;
    const int caret = command.code({line}, false);
    paint(height - 2, caret, "_", {Tone::accent});

    const auto count = model.hints.items.size();
    std::string keys = count ? " Tab Complete" : "";
    if (!model.input.empty()) keys += model.mode == Mode::arguments ? "  Enter Preview" : "  Enter Run";
    if (count > 1) {
        if (model.recalls(down)) keys += "  L/R ";
        else if (model.recalls(up)) keys += "  Down ";
        else keys += "  Up/Down ";
        keys += std::to_string(model.choice + 1) + "/" + std::to_string(count);
    }

    if (model.recalls(up)) keys += model.recalls(down) ? "  Up/Down History" : "  Up History";
    keys += "  Esc Cancel";
    paint(height - 1, 0, fit(keys, width), {Tone::hint});
}

static void append(std::string& keys, std::string_view hint, int width) {
    if (keys.size() + hint.size() <= static_cast<std::size_t>(width)) keys += hint;
}

static std::string listKeys(const Model& model, std::size_t links, int width) {
    const auto* row = model.current();
    const bool detail = model.mode == Mode::detail;
    std::string keys;
    if (row) {
        if (row->operation) {
            keys = " Enter Preview";
        } else if (links) {
            keys = width < 48 ? " Enter Links" : " Enter Browse links";
            keys += " (" + std::to_string(links) + ")";
        }

        if (detail) {
            keys += "  Space Summary";
        } else {
            keys += keys.empty() ? " Enter/Space " : "  Space ";
            if (row->target.kind == Kind::input) keys += "View entry";
            else keys += row->check ? "Trace" : "Details";
        }
    }

    if (!detail) append(keys, "  h Back", width);
    append(keys, "  / Find  : Cmd", width);
    append(keys, "  ? Help", width);
    if (!detail) append(keys, "  q Quit", width);
    return keys;
}

static std::string range(const Model& model, int height, int last) {
    const int offset = std::min(model.scroll, last);
    const int visible = pageSize(model.mode, height);
    return std::to_string(offset + 1) + "-" + std::to_string(offset + visible) +
           "/" + std::to_string(last + visible);
}

void drawFooter(const Model& model, const Display& selection, int width, int height,
                int last, const Paint& paint) {
    const auto mode = model.mode;
    if (mode == Mode::command || mode == Mode::arguments) {
        return drawPrompt(model, width, height, paint);
    }

    std::string keys;
    std::string status;
    if (mode == Mode::result || mode == Mode::help) {
        keys = " Space/Esc Close";
        if (last) {
            keys += mode == Mode::result ? "  PgUp/Dn " : "  j/k Scroll ";
            keys += range(model, height, last);
        }
        if (mode == Mode::result) append(keys, "  : Cmd  j/k Move  q Quit", width);
    } else if (mode == Mode::confirm) {
        status = "Preview";
        keys = " y Apply   Esc Cancel";
        if (last) {
            status += "   " + range(model, height, last);
            keys += "   j/k Scroll";
        }
    } else if (mode == Mode::search) {
        status = "/ " + model.input + "_";
        keys = " Enter Keep filter   Esc Cancel";
    } else {
        keys = listKeys(model, selection.relationships, width);
        if (!model.cursor.query.empty()) status = "/ " + model.cursor.query;
        if (model.canPreview() && selection.matches.value_or(false)) status = "p Preview   " + status;
        if (mode == Mode::detail && last) status = "PgUp/Dn " + range(model, height, last) + "   " + status;

        if (model.cursor.tree() && model.current()) {
            const auto branch = model.branch(model.cursor.index);
            if (branch == Branch::open) append(status, "Left Collapse  Right Child", width - 1);
            else if (branch == Branch::closed) append(status, "Right Expand", width - 1);
            else if (model.current()->depth) append(status, "Left Parent", width - 1);
            append(status, "   [ Collapse all  ] Expand all", width - 1);
        }
        if (!model.notice.empty()) status = model.notice;
    }

    if (!status.empty()) {
        const auto tone = model.notice.empty() ? Tone::accent : Tone::number;
        paint(height - 2, 0, fit(" " + status, width), {tone});
    }
    paint(height - 1, 0, fit(keys, width), {Tone::hint});
}

} // namespace strix::browser
