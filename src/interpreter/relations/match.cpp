// Match fields, linked contracts and live relationships with one set of
// rules for open positions, direction, row order and scalar answers.
#include "interpreter/relations/match.hpp"
#include "language/sequences/combine.hpp"

#include <algorithm>
#include <set>
#include <sstream>

namespace strix::relations {

Search::Search(const Reader& links, const std::string& name, std::optional<Scalar> target, bool symmetric)
    : links(links), name(name), target(std::move(target)), symmetric(symmetric) {
    std::istringstream input(name);
    std::string key;
    while (std::getline(input, key, '.')) path.push_back(key);
    if (path.empty()) throw runtimeFailure("InvalidOperand", "expected a relationship");
}

void Search::append(const Fact& row, const Keys& steps) {
    if (target && !(*target == row.target)) return;
    if (symmetric) {
        const auto back = links.follow(row.target, steps);
        if (std::find(back.begin(), back.end(), row.source) == back.end()) return;
    }
    rows.push_back(row);
}

void Search::visit(const Scalar& source, const Keys& steps, const std::string& key) {
    const auto* endpoint = target ? std::get_if<InstanceId>(&*target) : nullptr;
    for (const auto& end : links.follow(source, steps, endpoint)) append({source, key, end}, steps);
}

void Search::inspect(const Scalar& source) {
    if (name != "_") return visit(source, path, name);

    const auto* ref = std::get_if<Reference>(&source);
    if (ref && ref->selected) {
        for (const auto& row : links.contracts(*ref)) append(row, {row.path});
        return;
    }
    for (const auto& key : links.keys(source)) visit(source, {key}, key);
}

Value answer(Facts rows, const std::string& path, bool hasSource, bool hasTarget) {
    if (path == "_" || (!hasSource && !hasTarget)) return rows;
    if (hasSource && hasTarget) return Scalar{!rows.empty()};

    InstanceList ids;
    std::set<InstanceId> seen;
    for (const auto& row : rows) {
        const auto& match = hasSource ? row.target : row.source;
        const auto* id = std::get_if<InstanceId>(&match);
        if (!id) {
            if (hasSource && rows.size() == 1) return sequence::unpack(match);
            return rows;
        }
        if (seen.insert(*id).second) ids.push_back(*id);
    }
    return ids;
}

} // namespace strix::relations
