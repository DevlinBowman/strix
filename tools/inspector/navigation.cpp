// Follow the world's own relationships. Keep the trail and selection by
// identity so changes to eligibility can move a row without losing our place.
#include "inspector/model.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace strix::browser {

static std::string lowercase(std::string value) {
    for (auto& ch : value) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}

std::optional<Target> Model::selected() const {
    const auto* row = current();
    if (!row) return {};
    return row->target;
}

void Model::refresh(std::optional<Target> preferred) {
    if (cursor.section == Section::inputs) {
        rows.clear();
        for (const auto& entry : log->entries()) {
            rows.push_back({{Kind::input, std::to_string(entry.number)}, entry.heading()});
        }
    } else if (cursor.focus) {
        rows = inspection::related(world, *cursor.focus);
    } else if (cursor.tree()) {
        outline(preferred);
    } else {
        rows = inspection::index(world, cursor.section);
    }

    if (!cursor.query.empty()) {
        const auto query = lowercase(cursor.query);
        const auto misses = [&](const inspection::Link& row) {
            const auto terms = notation(world, row) + " " + row.target.name;
            if (lowercase(terms).find(query) != std::string::npos) return false;

            const auto* item = inspection::declaration(world, row.target);
            if (!item || item->parent.empty()) return true;
            return lowercase("^" + item->parent).find(query) == std::string::npos;
        };
        rows.erase(std::remove_if(rows.begin(), rows.end(), misses), rows.end());
    }

    if (preferred) {
        const auto same = [&](const auto& row) { return row.target == *preferred; };
        const auto found = std::find_if(rows.begin(), rows.end(), same);
        if (found != rows.end()) cursor.index = static_cast<int>(found - rows.begin());
    }
    cursor.index = std::clamp(cursor.index, 0, std::max(0, static_cast<int>(rows.size()) - 1));
}

void Model::refreshAfterCommand() {
    if (cursor.section != Section::inputs) return refresh(selected());

    cursor.index = 0;
    refresh();
}

void Model::visit(Cursor next) {
    auto target = selected();
    history.push_back({cursor, target});
    const bool switching = !next.focus && (cursor.focus || cursor.section != next.section);
    cursor = std::move(next);

    if (!switching || !target) return refresh();
    if (target->kind == Kind::opening && cursor.section == Section::instances) target->kind = Kind::instance;
    if (target->kind == Kind::instance && cursor.section == Section::world) target->kind = Kind::opening;
    refresh(target);

    // Enter Instances on a live row when the first group is a type heading.
    if (cursor.section == Section::instances && current() && current()->target.kind == Kind::symbol &&
        branch(cursor.index) == Branch::open) {
        ++cursor.index;
    }
}

bool Model::section(int code) {
    if (code == 'd') code = 'w';
    if (code == 'o') code = 'i';

    constexpr auto count = std::size(tabs);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& tab = tabs[i];
        const bool cycle = (code == '\t' || code == backTab) && cursor.section == tab.section;
        if (!cycle && code != tab.key) continue;

        const auto offset = code == backTab ? count - 1 : 1;
        const auto destination = cycle ? tabs[(i + offset) % count].section : tab.section;
        mode = Mode::list;
        visit({destination, {}, {}, 0});
        return true;
    }
    return false;
}

void Model::back() {
    if (!cursor.query.empty()) {
        cursor.query.clear();
        refresh(selected());
    } else if (!history.empty()) {
        auto previous = std::move(history.back());
        history.pop_back();
        cursor = std::move(previous.cursor);
        refresh(previous.selected);
    }
}

void Model::open() {
    const auto* row = current();
    if (!row) return;

    if (row->target.kind == Kind::input) return read(detail());
    if (row->operation) return propose();

    visit({cursor.section, row->target, {}, 0});
    if (!rows.empty()) return;

    back();
    read(detail());
}

std::string Model::trail(int width) const {
    if (!cursor.focus) return {};

    auto path = notation(world, {*cursor.focus});
    for (auto it = history.rbegin(); it != history.rend() && it->cursor.focus; ++it) {
        const auto parent = notation(world, {*it->cursor.focus});
        if (static_cast<int>(parent.size() + 3 + path.size()) > width) {
            if (static_cast<int>(path.size()) + 6 <= width) path = "... / " + path;
            break;
        }
        path = parent + " / " + path;
    }
    return path;
}

} // namespace strix::browser
