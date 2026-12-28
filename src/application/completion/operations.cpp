// Offer the actor's actual slots and the live subjects of authored actions.
// Transfers are filtered in zone order by their normal, noncommitting preview.
#include "application/completion/options.hpp"
#include "inspection/catalog.hpp"
#include "runtime/subjects/invoke.hpp"
#include "discovery/operations/match.hpp"

#include <algorithm>

namespace strix::completion {
namespace {

struct Suggestion {
    World& world;
    std::string name;
    InstanceId actor = {};
    std::string slot = {};

    bool needsArguments() const {
        return world.rules().clauses.at(name).parameters.size() > 1;
    }

    bool acceptsTarget(const InstanceId& id) const {
        if (needsArguments()) return true;

        try {
            return actions::match(world, {{name, actor, slot}, id});
        } catch (const std::runtime_error&) {
            // A broken calculation for this target must not hide the others.
            return false;
        }
    }

    bool transfer(Menu& menu, const Transfer& route, const Words& words) const {
        actions::Pattern pattern{Operation{name, actor, slot}};
        if (words.empty()) return actions::match(world, pattern);
        if (route.pick == Transfer::Pick::first) return false;

        const bool pick = !route.choice.empty();
        if (words.size() > 2 || (words.size() == 2 && !pick)) return false;

        if (words.size() == 2) {
            pattern.subject = subjectId(world, words[1]);
            menu.hint = "<" + route.choice + ">";
        }

        return actions::match(world, pattern, [&](const ActionRequest& input, const Invocation&) {
            if (!pattern.subject) {
                menu.instance(world, *input.subject, pick);
                return actions::Visit::nextSubject;
            }

            const auto& value = input.arguments.front();
            const auto* id = std::get_if<InstanceId>(&value);
            menu.add(id ? id->name : std::get<Atom>(value).text, route.choice);
            return actions::Visit::next;
        });
    }

    void offer(Menu& menu, const Words& words) const {
        const auto& rules = world.rules();
        const auto verb = slot.empty() ? name : actor.name + "." + slot;
        if (words.empty() ? !menu.accepts(verb) : words.front() != verb) return;

        const auto* symbol = rules.symbols.find(name);
        if (!symbol || !symbol->ready()) return;

        const auto* route = slot.empty() ? nullptr : world.transfer(name);
        if (route) {
            if (!transfer(menu, *route, words) || !words.empty()) return;

            const bool chosen = route->pick == Transfer::Pick::chosen;
            auto hint = route->from;
            if (route->from != route->to) hint += " -> " + route->to;
            if (!route->choice.empty()) hint += " <" + route->choice + ">";
            menu.add(verb, hint, chosen);
            return;
        }

        if (!rules.performs(name, strata::Effect::update)) return;
        const auto& body = rules.clauses.at(name);
        if (words.size() > 1) {
            return parameter(menu, world, body, words.size() - 1);
        }

        for (const auto& id : world.find(name)) {
            if (!acceptsTarget(id)) continue;
            if (words.empty()) {
                menu.add(verb, parameters(rules, name), true);
                return;
            }
            menu.instance(world, id, needsArguments());
        }
    }
};

// A player can be the target of an action without owning a slot for it.
// Match the typed identity and insert the full command in its authored order.
void subjects(Menu& menu, World& world, bool preview) {
    for (const auto& [id, instance] : world.instances()) {
        if (!menu.accepts(id.name)) continue;
        const auto start = menu.items.size();

        if (!preview) {
            const bool live = world.address(id.name).kind == Address::Kind::instance;
            const auto inspect = (live ? "@" : "; ") + id.name;
            menu.items.push_back({inspect, "^" + instance.definition, false});
        }

        const auto links = world.relationships(id);
        for (const auto& edge : links.edges) {
            if (edge.effect != strata::Effect::update || world.transfer(edge.source)) continue;

            const Suggestion action{world, edge.source};
            if (!action.acceptsTarget(id)) continue;

            const auto command = edge.source + " " + id.name;
            const auto signature = parameters(world.rules(), edge.source);
            menu.items.push_back({command, signature, action.needsArguments()});
        }

        // A complete identity takes precedence over longer slot prefixes.
        if (id.name == menu.prefix) {
            std::rotate(menu.items.begin(), menu.items.begin() + start, menu.items.end());
        }
    }
}

} // namespace

void operations(Menu& menu, World& world, const Words& words, bool preview) {
    const auto offer = [&](const Suggestion& op) {
        try {
            op.offer(menu, words);
        } catch (const std::runtime_error&) {
            // One unresolved selector must not hide other operations.
        }
    };

    for (const auto& op : inspection::assignedOperations(world)) {
        offer({world, op.name, op.actor, op.slot});
    }

    for (const auto& [name, body] : world.rules().clauses) {
        if (!world.transfer(name)) offer({world, name});
    }
    if (words.empty() && !menu.prefix.empty()) subjects(menu, world, preview);
}

} // namespace strix::completion
