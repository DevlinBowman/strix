// Keep folds local to each browser tab. Rebuild visible branches from live
// relationships so searches, transfers and history follow the selected object.
#include "inspector/model.hpp"

#include <algorithm>
#include <utility>

namespace strix::browser {

Branch Model::branch(int index) const {
    if (!cursor.tree() || index < 0 || index >= static_cast<int>(branches.size())) return Branch::leaf;
    return branches[index];
}

static bool hasChildren(const inspection::Links& entries, std::size_t index) {
    return index + 1 < entries.size() && entries[index + 1].depth > entries[index].depth;
}

void Model::outline(const std::optional<Target>& preferred) {
    auto entries = inspection::outline(world, cursor.section);
    auto& closed = folds[cursor.section];

    // Reveal just the ancestors of a selection returned from outside the tree.
    if (preferred && !closed.empty()) {
        const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& row) {
            return row.target == *preferred;
        });
        if (found != entries.end()) {
            int depth = found->depth;
            for (auto it = found; it != entries.begin() && depth > 0;) {
                --it;
                if (it->depth >= depth) continue;
                depth = it->depth;
                closed.erase({it->target.kind, it->target.name});
            }
        }
    }

    rows.clear();
    branches.clear();
    for (std::size_t i = 0; i < entries.size();) {
        auto& entry = entries[i];
        auto state = Branch::leaf;
        if (hasChildren(entries, i)) {
            const auto& target = entry.target;
            state = closed.count({target.kind, target.name}) ? Branch::closed : Branch::open;
        }

        const int depth = entry.depth;
        branches.push_back(state);
        rows.push_back(std::move(entry));
        ++i;
        if (state == Branch::closed) {
            while (i < entries.size() && entries[i].depth > depth) ++i;
        }
    }
}

void Model::fold(int code) {
    const auto* row = current();
    if (!row) return;

    const auto state = branch(cursor.index);
    auto& closed = folds[cursor.section];
    const auto& target = row->target;
    if (code == '[' || code == ']') {
        if (code == '[') {
            const auto entries = inspection::outline(world, cursor.section);
            for (std::size_t i = 0; i < entries.size(); ++i) {
                if (!hasChildren(entries, i)) continue;
                const auto& item = entries[i].target;
                closed.emplace(item.kind, item.name);
            }

            while (rows[cursor.index].depth) --cursor.index;
        } else {
            closed.clear();
        }
        refresh(selected());
    } else if (code == left && state == Branch::open) {
        closed.emplace(target.kind, target.name);
        refresh(selected());
    } else if (code == right && state == Branch::closed) {
        closed.erase({target.kind, target.name});
        refresh(selected());
    } else if (code == right && state == Branch::open) {
        ++cursor.index;
    } else if (code == left && row->depth) {
        while (rows[cursor.index].depth >= row->depth) --cursor.index;
    } else {
        return;
    }

    if (mode == Mode::detail) read(detail());
}

} // namespace strix::browser
