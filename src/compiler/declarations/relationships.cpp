// Attach addressed contributions to the same declarations as scoped facts.
// The full index is built first so circular references never require recursive creation.
#include "compiler/declarations/collect.hpp"
#include "language/values.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace strix {
namespace {

struct Index {
    std::map<std::string, Declaration*> items;
    std::map<std::string, std::string> aliases;

    std::string resolve(std::string name, const Source& at) const {
        std::set<std::string> seen;
        while (aliases.count(name)) {
            if (!seen.insert(name).second) at.fail("cyclic alias " + name);
            name = aliases.at(name);
        }
        return name;
    }

    Declaration& owner(std::string path, const Source& at) const {
        if (path.empty()) at.fail("missing relationship source");
        if (path.front() == '@') path = "@" + resolve(path.substr(1), at);
        auto item = items.find(path);
        if (item == items.end()) at.fail("unknown relationship source " + path);
        return *item->second;
    }

    bool live(std::string type, const Binding& supplied) const {
        std::set<std::string> seen;
        while (items.count("^" + type) && seen.insert(type).second) {
            const auto& model = *items.at("^" + type);
            for (const auto& field : model.bindings) {
                if (field.key != supplied.key) continue;
                if (field.live || !field.arrow.empty()) return true;
                if (field.value.find('^') == 0) {
                    return symbol(supplied.value) && !primitive(field.value.substr(1));
                }
            }
            type = model.parent;
        }
        return false;
    }

    void attach(Binding field) const {
        const auto split = field.key.rfind('.');
        if (split == std::string::npos) field.at.fail("expected a relationship path");

        auto& target = owner(field.key.substr(0, split), field.at);
        field.key.erase(0, split + 1);
        if (!identifier(field.key)) field.at.fail("invalid field " + field.key);
        target.bindings.push_back(std::move(field));
    }
};

} // namespace

void mergeRelationships(Document& source) {
    Index index;
    for (auto& item : source) {
        if (item.openingBindings) {
            for (const auto& binding : item.bindings) {
                auto target = binding.value;
                if (!target.empty() && target.front() == '@') target.erase(0, 1);
                if (symbol(target)) index.aliases.emplace(binding.key, target);
            }
        } else if (!item.contribution && item.identity() != "_") {
            index.items.emplace((item.instance ? "@" : "^") + item.identity(), &item);
        }
    }

    for (const auto& item : source) {
        if (item.contribution) index.attach(item.bindings.front());
    }

    std::vector<Binding> inverse;
    for (auto& item : source) {
        if (item.contribution || item.openingBindings || !item.result.empty()) continue;
        for (auto& field : item.bindings) {
            if (field.ordered) continue;
            if (item.instance && field.arrow.empty() && index.live(item.parent, field)) {
                field.live = true;
            }
            if (field.arrow.empty() && !(item.instance && field.live)) continue;
            if (!identifier(field.key)) field.at.fail("invalid relationship " + field.key);
            if (field.value.empty()) field.at.fail("missing relationship destination");

            if (item.instance) {
                const auto name = field.value.substr(field.value.front() == '@' ? 1 : 0);
                if (!symbol(name)) field.at.fail("expected a live relationship destination");
                field.value = "@" + index.resolve(name, field.at);
            } else if (field.value.front() != '^') {
                field.at.fail("expected a relationship type");
            }

            if (field.arrow != "<->") continue;
            if (item.identity() == "_") field.at.fail("symmetric relationship requires a named source");
            const auto origin = (item.instance ? "@" : "^") + item.identity();
            field.arrow = "->";
            if (field.value == origin) continue;

            Binding back{field.at, field.value + "." + field.key, origin, {}};
            back.arrow = "->";
            inverse.push_back(std::move(back));
        }
    }

    for (auto& field : inverse) index.attach(std::move(field));
    source.erase(std::remove_if(source.begin(), source.end(), [](const auto& item) {
        return item.contribution;
    }), source.end());
}

} // namespace strix
