// Show the structural requirements Strix can establish before selecting a live instance.
#include "discovery/rules/consequences.hpp"
#include "inspection/reports/inspect.hpp"
#include "language/universe/universe.hpp"

#include <ostream>
#include <set>

namespace strix {

static void policy(std::ostream& out, const Rulebook& rules, const std::string& name,
                   const std::string& key, const std::string& indent) {
    if (key.empty()) return;

    const auto& type = rules.declaration(name).parent;
    const auto& helper = rules.universe->policy(type, key);
    out << indent << key << " : @" << helper.name << '\n';
}

static void condition(std::ostream& out, const Rulebook& rules, const std::string& filter,
                      const std::string& indent) {
    const auto& role = rules.role(filter);
    const auto& item = rules.declaration(filter);
    if (item.name != filter) {
        source(out, item, {indent, {}});
    } else {
        const auto& clause = required(item, role.expression);
        out << indent << clause.key << " : " << clause.value << '\n';
    }
    policy(out, rules, filter, role.result, indent);
}

void requirements(std::ostream& out, const Rulebook& rules, const std::string& name) {
    const auto path = rules.selection(name);
    if (path.action.empty() && path.filters.size() == 1 && path.alternatives.empty()) return;

    out << (path.action.empty() ? "    Refines\n" : "    Requires\n");
    out << "        ^" << path.model << '\n';
    if (!path.alternatives.empty()) {
        const auto& owner = path.filters.empty() ? path.action : path.filters.front();
        out << "        ^" << rules.selector(owner) << '\n';
    }
    for (const auto& filter : path.filters) {
        if (filter == name) continue;

        out << "        ^" << filter << '\n';
        condition(out, rules, filter, "            ");
    }
    if (path.action.empty()) return;

    const auto& role = rules.role(name);
    policy(out, rules, name, role.guard, "        ");

    const auto& schema = rules.catalog.definition(path.model).schema;
    const auto& body = rules.clauses.at(name);
    std::vector<strata::Impact> possible;
    std::set<std::string> seen;
    out << "    Changes\n";
    if (!body.steps.empty()) {
        const auto& clause = required(rules.declaration(name), role.expression);
        for (const auto& row : clause.entries) out << "        " << row.value << '\n';
    }
    for (const auto& mutation : body.mutations) {
        const auto& field = body.nodes[mutation.destination].text;
        out << "        " << field << " : ^" << schema.at(field).type << '\n';
        policy(out, rules, name, role.result, "        ");

        const auto effects = rules.consequences(path, mutation);
        if (effects.before.empty()) {
            out << "            No eligible value\n";
            return;
        }
        if (effects.before.boundedOnBothSides()) {
            out << "            Before : " << effects.before.lower << " .. " << effects.before.upper << '\n';
        }
        if (effects.after) {
            const auto& range = *effects.after;
            out << "            After : " << range.lower;
            if (range.lower != range.upper) out << " .. " << range.upper;
            out << '\n';
        }

        if (!effects.preserved.empty()) {
            out << "    Preserves\n";
            for (const auto& filter : effects.preserved) out << "        ^" << filter << '\n';
        }
        for (const auto& effect : effects.possible) {
            if (seen.insert(effect.selector).second) possible.push_back(effect);
        }
    }
    if (possible.empty()) return;

    out << "    May affect\n";
    for (const auto& effect : possible) {
        out << "        " << effect.selector << '\n';
        for (const auto& action : effect.actions) out << "            " << action << '\n';
    }
}

} // namespace strix
