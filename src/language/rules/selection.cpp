// Resolve roles and shared selection paths from linked declarations before testing any live subject.
#include "language/rules/rules.hpp"
#include "language/universe/universe.hpp"

#include <algorithm>

namespace strix {

const strata::Roles& Rulebook::roles() const {
    return universe->roles();
}

const Declaration& Rulebook::declaration(const std::string& name) const {
    return declarations.at(symbols.origin(name));
}

bool Rulebook::hasClause(const std::string& name) const {
    return clauses.count(name) || symbols.origin(name) != name;
}

// Named outcomes, including fallbacks with no predicate, can be followed to
// their subjects. A guarantee checks a state without granting membership.
bool Rulebook::selectsSubjects(const std::string& name) const {
    return hasClause(name) && !peerGroup(name) && !performs(name, strata::Effect::guarantee);
}

const strata::Role& Rulebook::role(const std::string& name) const {
    return roles().at(declaration(name).parent);
}

bool Rulebook::performs(const std::string& name, strata::Effect effect) const {
    const auto item = declarations.find(symbols.origin(name));
    if (item == declarations.end()) return false;

    const auto& supplied = roles();
    const auto entry = supplied.find(item->second.parent);
    return entry != supplied.end() && entry->second.effect == effect;
}

bool Rulebook::peerGroup(const std::string& name) const {
    const auto group = branches.find(name);
    return group != branches.end() && group->second.peers();
}

std::vector<std::string> Rulebook::derivedFields(const std::string& model) const {
    std::vector<std::string> names;
    for (const auto& [name, group] : branches) {
        if (group.peers() && catalog.read(model, name).derived) names.push_back(name);
    }
    return names;
}

const std::vector<std::string>& Rulebook::selectors(const std::string& name) const {
    return required(declaration(name), role(name).subject).references;
}

std::string Rulebook::selector(const std::string& name) const {
    return required(declaration(name), role(name).subject).value.substr(1);
}

strata::Selection Rulebook::selection(const std::string& name) const {
    symbols.require(name);
    strata::Selection path{name, {}, {}};
    while (hasClause(path.model)) {
        if (performs(path.model, strata::Effect::update)) path.action = path.model;
        else path.filters.push_back(path.model);

        const auto& parents = selectors(path.model);
        if (parents.size() > 1) {
            path.alternatives = parents;
            // The compiled subject type is common to every alternative.
            path.model = subjectModels.at(symbols.origin(path.model));
            break;
        }
        path.model = parents.front();
    }
    if (!catalog.instantiable(path.model)) throw runtimeFailure("Undefined", "unknown selector " + name, name);

    std::reverse(path.filters.begin(), path.filters.end());
    return path;
}

} // namespace strix
