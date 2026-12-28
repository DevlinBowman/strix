// List each outcome by reference and show its shared declaration in full on focus.
// A live check adds only the declarations actually reached during evaluation.
#include "inspector/model.hpp"
#include "inspection/reports/inspect.hpp"

#include <sstream>

namespace strix::browser {

std::string notation(const World& world, const inspection::Link& link) {
    if (!link.token.empty()) return link.token;
    const auto& target = link.target;
    const auto& name = target.name;
    if (target.kind == Kind::instance) {
        const auto& zones = world.zones().all();
        const auto zone = zones.find({name});
        if (zone != zones.end()) return zoneHead(zone->second);

        const auto& object = world.instance({name});
        return (object.changed() ? "* " : "") + instanceHead({name}, object.definition);
    }
    if (const auto* item = inspection::declaration(world, target)) {
        if (target.kind == Kind::symbol && world.rules().symbols.origin(name) != name) return "^" + name;
        return declarationHead(*item);
    }

    const auto* entry = world.rules().symbols.find(name);
    if (target.kind == Kind::symbol && entry && !entry->defined() && !entry->users.empty()) {
        const auto& use = entry->users.front();
        return use.call ? name : use.token;
    }
    return "^" + name;
}

std::string context(const World& world, const Target& target, const inspection::Links& links) {
    if (target.kind == Kind::instance) return liveContext(world.rules(), links);

    std::ostringstream out;
    for (const auto& link : links) {
        if (link.check || link.operation) out << notation(world, link) << '\n';
    }
    if (out.tellp() > 0) return out.str();

    const auto& rules = world.rules();
    if (target.kind != Kind::symbol || !rules.hasClause(target.name)) return {};
    return rules.symbols.find(target.name)->ready() ? "(none)\n" : "";
}

static Block authored(const Declarations& definitions, const Declaration& item, std::optional<bool> matches = {}) {
    std::ostringstream out;
    source(out, item, {{}, {}, &definitions});
    return {out.str(), matches};
}

static void checked(Display& display, const World& world, const ShowInstance& show,
                    const inspection::Check& check, const Eligibility& result) {
    const auto& definitions = world.rules().declarations;
    if (world.rules().performs(check.rule, strata::Effect::update)) {
        display.blocks.push_back(authored(definitions, definitions.at(check.rule), display.matches));
    }

    std::ostringstream out;
    showSubject(out, world, show, check.subject);
    display.blocks.push_back({out.str()});
    const auto filters = [&](const auto& self, const auto& path) -> void {
        for (const auto& step : path) {
            for (const auto& source : step.sources) self(self, source);
            if (!world.rules().performs(step.name, strata::Effect::membership)) continue;
            const auto& item = world.rules().declaration(step.name);
            display.blocks.push_back(authored(definitions, item, step.outcome == Eligibility::Outcome::satisfied));
        }
    };
    filters(filters, result.lineage());
}

Display Model::display(const inspection::Link& row, bool expanded) const {
    Display result{notation(world, row), {}, {}};
    const auto& [kind, name] = row.target;
    if (kind == Kind::input) {
        const auto& entry = log->at(name);
        if (entry.failed) result.matches = false;
        if (expanded) {
            result.report = &entry.evidence;
            result.blocks.push_back({entry.evidence.text});
        }
        return result;
    }

    const auto& rules = world.rules();
    try {
        inspection::Links links;
        if (expanded) {
            links = inspection::related(world, row.target);
            result.relationships = links.size();
        }

        if (row.operation) {
            result.matches = true;
            if (expanded && row.operation->sharedDestination) {
                std::ostringstream out;
                showSubject(out, world, show, *row.operation->sharedDestination);
                result.blocks.push_back({out.str()});
            }
        }

        if (row.check) {
            if (!expanded) {
                result.matches = true;
                return result;
            }

            const auto& [rule, subject] = *row.check;
            const auto decision = world.eligibility(rule, subject);
            result.matches = decision.accepted();
            checked(result, world, show, *row.check, decision);
            return result;
        }

        const auto* entry = kind == Kind::symbol ? rules.symbols.find(name) : nullptr;
        if (entry && !entry->ready()) result.matches = false;
        if (kind == Kind::opening && world.pending().count({name})) result.matches = false;
        if (!expanded) return result;

        if (const auto* item = inspection::declaration(world, row.target)) {
            result.blocks.push_back(authored(inspection::definitions(rules, kind), *item));
            if (rules.peerGroup(rules.symbols.origin(name)) && entry && !entry->ready()) {
                result.blocks.push_back({rules.symbols.problem(name), false});
            }
        } else if (kind == Kind::instance) {
            std::ostringstream out;
            showSubject(out, world, show, {name});
            result.blocks.push_back({out.str()});
        } else {
            // A supplied or unresolved name can have users before it has a body.
            result.blocks.push_back({result.heading, result.matches});
            for (const auto& use : links) {
                if (const auto* item = inspection::declaration(world, use.target)) {
                    result.blocks.push_back(authored(inspection::definitions(rules, use.target.kind), *item));
                }
            }
        }

        const auto live = context(world, row.target, links);
        if (!live.empty()) result.blocks.push_back({live});
    } catch (const std::runtime_error& error) {
        result.matches = false;
        result.blocks.push_back({error.what(), false});
    }
    return result;
}

} // namespace strix::browser
