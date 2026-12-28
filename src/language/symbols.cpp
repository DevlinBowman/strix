// Index direct links at the authored site. Follow them backwards once from
// missing definitions, retaining a shortest explanation even in cyclic data.
#include "language/symbols.hpp"
#include "language/values.hpp"

#include <queue>
#include <stdexcept>
#include <utility>

namespace strix {

std::string subject(const Declaration& item) {
    if (item.anonymous()) return ":: _ ^" + item.parent + " at " + item.at.location();
    if (!item.instance) return item.name;
    if (item.identity() == "_") return "; _ at " + item.at.location();
    return "; " + item.identity();
}

Symbols::Symbols(const NativeNames& native) {
    for (const auto& [name, origin] : native) {
        entries[name].universe = origin;
        roles.emplace(name, "");
    }
}

const Symbol* Symbols::find(const std::string& name) const {
    const auto item = entries.find(name);
    return item == entries.end() ? nullptr : &item->second;
}

void Symbols::observe(const Declaration& item, ExternalBindings bindings) {
    const auto owner = subject(item);
    auto& entry = entries[owner];
    if (!entry.universe.empty() && !item.instance) item.at.fail("reserved role " + owner);
    entry.declared = true;
    indexMessages(owner, item);

    if (item.instance) entry.instanceOf = item.parent;

    // Expression references are indexed after resolving lexical names.
    if (!item.result.empty()) return;

    if (!item.parent.empty()) {
        reference(owner, "", "^" + item.parent, item.at);
        const auto role = roles.find(item.parent);
        if (!item.instance && role != roles.end() && role->second.empty()) {
            roles.emplace(owner, item.parent);
        }
    }

    for (const auto& binding : item.bindings) {
        // An external clause may start with a reference and continue as
        // an expression. Its linker records the individual operands.
        if (binding.references.size() > 1) {
            for (const auto& name : binding.references) reference(owner, binding.key, "^" + name, binding.at);
            continue;
        }
        if (roles.count(owner) && binding.value.find_first_of("^@") == 0) {
            if (bindings == ExternalBindings::expressions && binding.value.front() == '@') continue;
            if (!symbol(binding.value.substr(1))) continue;
        }
        if (item.instance && binding.value.find('@') == 0) {
            const auto live = "; " + binding.value.substr(1);
            if (!binding.arrow.empty() || binding.live) {
                entries[live].users.push_back({owner, binding.key, binding.value, binding.at});
                continue;
            }
        }
        reference(owner, binding.key, binding.value, binding.at);
        const auto observeRow = [&](const auto& visit, const Binding& row) -> void {
            if (row.ordered) {
                for (const auto& child : row.entries) visit(visit, child);
                return;
            }

            if (binding.ordered && item.instance && row.value.find('@') == 0) {
                const auto name = row.value.substr(1);
                const auto* target = find(name);
                if (!target || !target->defined()) {
                    entries["; " + name].users.push_back({owner, binding.key, row.value, row.at});
                    return;
                }
            }
            reference(owner, binding.key, row.key, row.at);
            const auto site = binding.ordered ? binding.key : binding.key + "[" + row.key + "]";
            reference(owner, site, row.value, row.at);
        };
        for (const auto& row : binding.entries) observeRow(observeRow, row);
    }
}

// Several names can originate in one declaration. They have distinct users
// and share the original definition's requirements and source location.
void Symbols::output(const Declaration& item, const Binding& binding, bool peer) {
    const auto& name = peer ? binding.key : binding.value;
    if (!symbol(name) || primitive(name)) binding.at.fail("expected a name after " + binding.key);

    auto& entry = entries[name];
    if (entry.defined()) binding.at.fail("duplicate definition " + name);
    entry.declared = true;
    entry.declaredBy = subject(item);
    roles.emplace(name, item.parent);
    auto& origin = entries.at(entry.declaredBy);
    origin.users.push_back({name, peer ? "" : binding.key, "^" + entry.declaredBy, binding.at, false, peer});
}

const std::string& Symbols::origin(const std::string& name) const {
    const auto* entry = find(name);
    return entry && !entry->declaredBy.empty() ? entry->declaredBy : name;
}

void Symbols::resolve() {
    std::queue<std::string> pending;
    for (auto& [name, entry] : entries) {
        entry.blockedBy.reset();
        if (!entry.defined() || entry.issue) pending.push(name);
    }

    while (!pending.empty()) {
        const auto name = pending.front();
        pending.pop();

        const auto& entry = entries.at(name);
        for (const auto& use : entry.users) {
            auto& owner = entries.at(use.owner);
            if (owner.blockedBy || owner.issue) continue;

            // A declared operation can be named as data before it can run.
            if (!use.call && !use.property && use.token.front() == '@' && roles.count(name)) continue;

            owner.blockedBy.emplace(name, use);
            pending.push(use.owner);
        }
    }
}

// Only supplied roles connect two scopes. Track the actual symbols so
// unrelated declarations with identical spellings remain independent.
std::vector<Trace> Symbols::traces(const std::string& target, const Symbols* consumer) const {
    std::vector<Trace> result;
    const auto* root = find(target);
    if (!root) return result;

    struct Step {
        const Use* use;
        const Symbol* next;
    };
    std::map<const Symbol*, Step> toward;
    std::queue<std::pair<const Symbols*, std::string>> pending;
    toward.emplace(root, Step{});
    pending.emplace(this, target);

    while (!pending.empty()) {
        const auto [scope, name] = pending.front();
        pending.pop();

        const auto* entry = scope->find(name);
        const auto follow = [&](const Symbols& index, const Symbol& symbol) {
            for (const auto& link : symbol.users) {
                const auto* owner = &index.entries.at(link.owner);
                if (toward.emplace(owner, Step{&link, entry}).second) pending.emplace(&index, link.owner);
            }
        };
        follow(*scope, *entry);

        const auto* imported = scope == this && consumer ? consumer->find(name) : nullptr;
        if (imported && imported->supplied) {
            follow(*consumer, *imported);
            if (!imported->users.empty()) continue;
        }

        if (!entry->users.empty() || entry == root) continue;

        Trace path;
        while (entry != root) {
            const auto& step = toward.at(entry);
            path.push_back(*step.use);
            entry = step.next;
        }
        result.push_back(std::move(path));
    }

    return result;
}

void Symbols::expect(const std::string& name, Expectation expectation) {
    entries.at(name).expected.push_back(std::move(expectation));
}

void Symbols::supply(const std::string& role, const Symbols& provider) {
    entries.at(role).supplied = true;
    const auto found = provider.messages.find(role);
    if (found != provider.messages.end()) messages.emplace(role, found->second);
}

} // namespace strix
