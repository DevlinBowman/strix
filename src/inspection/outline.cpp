// Arrange authored definitions by ancestry and live records by ownership and location.
// Each row keeps its original destination, even when its parent appears later.
#include "inspection/catalog.hpp"

#include <algorithm>
#include <utility>

namespace strix::inspection {
namespace {

std::string liveSubject(const expression::Function& function) {
    const expression::Parameter* subject = nullptr;
    for (const auto& input : function.parameters) {
        if (!input.live) continue;
        if (subject) return {};
        subject = &input;
    }

    if (!subject) return {};
    if (!subject->membership.empty()) return subject->membership;
    return function.nodes.at(subject->slot).type;
}

std::string parentOf(const World& world, const Target& target) {
    const auto* item = declaration(world, target);
    if (!item) return {};
    if (target.kind == Kind::opening) return item->parent;

    const auto& rules = world.rules();
    const auto& origin = rules.symbols.origin(target.name);
    if (origin != target.name && !item->anonymous()) return origin;

    const auto model = rules.subjectModels.find(origin);
    if (model != rules.subjectModels.end()) {
        const auto& sources = rules.selectors(origin);
        if (sources.size() == 1) return sources.front();
        return model->second;
    }

    const auto function = rules.functions.find(origin);
    if (function != rules.functions.end()) return liveSubject(function->second);
    return item->parent;
}

using Group = std::vector<std::size_t>;
using Groups = std::vector<Group>;

// Use one traversal for both outlines, including unfinished or cyclic data.
Links flatten(Links entries, const Groups& children, const Group& roots) {
    Links rows;
    std::vector<bool> seen(entries.size());
    std::vector<std::pair<std::size_t, int>> stack;
    const auto append = [&](std::size_t start) {
        stack.emplace_back(start, 0);
        while (!stack.empty()) {
            const auto [i, depth] = stack.back();
            stack.pop_back();
            if (seen[i]) continue;

            seen[i] = true;
            entries[i].depth = depth;
            rows.push_back(std::move(entries[i]));

            const auto& group = children[i];
            for (auto it = group.rbegin(); it != group.rend(); ++it) {
                stack.emplace_back(*it, depth + 1);
            }
        }
    };

    for (auto i : roots) append(i);
    // Unfinished worlds can contain cycles with no root. Keep them inspectable.
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (!seen[i]) append(i);
    }
    return rows;
}

Links authored(const World& world, Links entries) {
    // Files can declare helpers before any types. Keep those helpers last
    // among their siblings without changing the order of peer outcomes.
    const auto& functions = world.rules().functions;
    std::stable_partition(entries.begin(), entries.end(), [&](const Link& row) {
        return row.target.kind != Kind::symbol || !functions.count(row.target.name);
    });

    std::map<std::string, std::size_t> symbols;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& target = entries[i].target;
        if (target.kind == Kind::symbol) symbols.emplace(target.name, i);
    }

    Group roots;
    Groups children(entries.size());
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto parent = symbols.find(parentOf(world, entries[i].target));
        if (parent == symbols.end()) roots.push_back(i);
        else children[parent->second].push_back(i);
    }

    for (auto& group : children) {
        std::stable_partition(group.begin(), group.end(), [&](std::size_t child) {
            return entries[child].target.kind == Kind::opening;
        });
    }
    return flatten(std::move(entries), children, roots);
}

Links live(const World& world, Links entries) {
    std::map<InstanceId, std::size_t> positions;
    Group pending;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& target = entries[i].target;
        if (target.kind == Kind::instance) positions.emplace(InstanceId{target.name}, i);
        else pending.push_back(i);
    }

    Groups children(entries.size());
    std::vector<bool> nested(entries.size());
    const auto& zones = world.zones().all();
    for (const auto& [id, zone] : zones) {
        const auto collection = positions.at(id);
        if (zone.owner) {
            children[positions.at(*zone.owner)].push_back(collection);
            nested[collection] = true;
        }

        for (const auto& member : zone.members) {
            const auto index = positions.at(member);
            children[collection].push_back(index);
            nested[index] = true;
        }
    }

    // Put owners first, then shared collections. Group remaining records
    // under their real definitions so generated instances stay navigable.
    Group roots;
    Group shared;
    std::map<std::string, Group> byType;
    for (const auto& [id, i] : positions) {
        if (nested[i]) continue;
        if (zones.count(id)) shared.push_back(i);
        else if (!children[i].empty()) roots.push_back(i);
        else byType[world.instance(id).definition].push_back(i);
    }

    roots.insert(roots.end(), shared.begin(), shared.end());
    for (auto& [name, members] : byType) {
        roots.push_back(entries.size());
        entries.push_back({{Kind::symbol, name}});
        children.push_back(std::move(members));
    }
    roots.insert(roots.end(), pending.begin(), pending.end());
    return flatten(std::move(entries), children, roots);
}

} // namespace

Links outline(const World& world, Section section) {
    auto entries = index(world, section);
    if (section == Section::world) return authored(world, std::move(entries));
    if (section == Section::instances) return live(world, std::move(entries));
    return entries;
}

} // namespace strix::inspection
