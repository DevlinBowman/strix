// Follow only membership tests that read this field on the affected subject,
// then follow the refinements and action targets that depend on those tests.
#include "language/rules/rules.hpp"

#include <queue>
#include <set>
#include <utility>

namespace strix {

// A predicate can depend on a live address or a membership through several
// helper calls. Keep the final use so cycle reports can point to its source.
static Trace predicateUsers(const Rulebook& rules, const Symbol& symbol,
                            const std::function<bool(const Use&)>& reads) {
    Trace result;
    std::queue<std::string> pending;
    std::set<std::string> seen;
    const auto follow = [&](const Use& use) {
        if (!seen.insert(use.owner).second) return;
        if (rules.functions.count(use.owner)) pending.push(use.owner);
        else if (rules.performs(use.owner, strata::Effect::membership)) result.push_back(use);
    };

    for (const auto& use : symbol.users) {
        if (reads(use)) follow(use);
    }

    while (!pending.empty()) {
        const auto* entry = rules.symbols.find(pending.front());
        pending.pop();
        for (const auto& use : entry->users) {
            if (use.call) follow(use);
        }
    }
    return result;
}

Trace Rulebook::dependents(const std::string& type) const {
    auto result = predicateUsers(*this, *symbols.find(type), [&](const Use& use) {
        if (use.token.front() != '^') return false;
        const auto fn = functions.find(use.owner);
        if (fn == functions.end()) return true;

        for (const auto& input : fn->second.parameters) {
            if (input.membership == type) return true;
        }
        return false;
    });

    // Every outcome can change the value seen by a reader of the group.
    const auto& origin = symbols.origin(type);
    if (peerGroup(origin)) {
        const auto readers = predicateUsers(*this, *symbols.find(origin), [](const Use& use) {
            return use.property;
        });
        result.insert(result.end(), readers.begin(), readers.end());
    }
    return result;
}

// A whole instance passed as an argument can expose any of its fields.
std::vector<std::string> Rulebook::observers(const InstanceId& id, const std::string& field) const {
    const auto* instance = symbols.find("; " + id.name);
    // A multi-step read depends on the terminal field even when the first
    // subject is a parameter. Re-evaluate those selectors against both views.
    std::vector<std::string> result;
    const auto watches = [&](const expression::Function& body) {
        for (const auto& node : body.nodes) {
            if (node.kind != expression::Kind::field || node.text != field) continue;
            const auto& parent = body.nodes[node.inputs.front()];
            if (parent.kind == expression::Kind::field || parent.kind == expression::Kind::local ||
                parent.kind == expression::Kind::call) return true;
        }
        return false;
    };
    for (const auto& [name, clause] : clauses) {
        if (performs(name, strata::Effect::membership) && watches(clause) && symbols.find(name)->ready()) {
            result.push_back(name);
        }
    }
    for (const auto& [name, function] : functions) {
        if (!watches(function)) continue;
        const auto readers = predicateUsers(*this, *symbols.find(name), [](const Use& use) { return use.call; });
        for (const auto& use : readers) {
            if (symbols.find(use.owner)->ready()) result.push_back(use.owner);
        }
    }
    if (!instance) return result;

    // An addressed property can depend on several fields. Consult the same
    // dependency walk as a local read before involving other instances.
    std::optional<std::set<std::string>> affected;
    const auto address = "@" + id.name;
    const auto users = predicateUsers(*this, *instance, [&](const Use& use) {
        if (use.token == address || use.token == address + "." + field) return true;

        const auto prefix = address + ".";
        if (use.token.find(prefix) != 0) return false;
        const auto property = use.token.substr(prefix.size());
        if (!catalog.read(instance->instanceOf, property).derived) return false;

        if (!affected) {
            affected.emplace();
            followField({instance->instanceOf}, field, [&](const strata::Impact& impact) {
                affected->insert(symbols.origin(impact.selector));
                return true;
            });
        }
        return affected->count(property) != 0;
    });

    for (const auto& use : users) {
        if (symbols.find(use.owner)->ready()) result.push_back(use.owner);
    }
    return result;
}

void Rulebook::followField(const std::vector<std::string>& models, const std::string& field,
                           const std::function<bool(strata::Impact)>& visit,
                           const std::vector<std::string>& observers) const {
    std::queue<std::string> pending;
    std::set<std::string> seen;
    const auto enqueue = [&](const std::string& name) {
        const auto& origin = symbols.origin(name);
        if (!seen.insert(origin).second) return;
        for (const auto& output : branches.at(origin).outputs) pending.push(output);
    };

    for (const auto& owner : observers) enqueue(owner);

    // Descendants can share a field with a base model. A call within a
    // predicate has already attributed its reads to the containing clause.
    std::set<std::string> examined;
    for (auto model : models) {
        while (!model.empty() && examined.insert(model).second) {
            for (const auto& use : symbols.find(model)->expected) {
                if (!use.reference.empty() || use.field != field) continue;
                if (!performs(use.owner, strata::Effect::membership)) continue;
                if (!symbols.find(use.owner)->ready()) continue;

                if (subjectModels.at(symbols.origin(use.owner)) == model) enqueue(use.owner);
            }
            model = catalog.definition(model).parent;
        }
    }

    while (!pending.empty()) {
        const auto name = pending.front();
        pending.pop();

        strata::Impact impact{name, {}};
        for (const auto& use : symbols.find(name)->users) {
            if (use.token.front() != '^' || use.shared) continue;
            if (!symbols.find(use.owner)->ready()) continue;

            if (performs(use.owner, strata::Effect::update) && use.site == role(use.owner).subject) {
                impact.actions.push_back(use.owner);
            }
        }

        // A live preview can stop here when the parent stayed unchanged.
        if (visit(std::move(impact))) {
            for (const auto& child : dependents(name)) {
                if (symbols.find(child.owner)->ready()) enqueue(child.owner);
            }
        }
    }
}

} // namespace strix
