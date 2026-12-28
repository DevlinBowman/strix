// Discover field declarations and spelling alternatives only after ordinary
// resolution fails. Suggestions never change the meaning of a Strix name.
#include "inspection/description/reading.hpp"

#include <algorithm>
#include <cctype>

namespace strix::inspection::reading {
namespace {

std::string folded(std::string text) {
    for (auto& ch : text) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return text;
}

std::string choices(std::string message, const Words& names) {
    for (const auto& name : names) message += "\n    :describe " + name;
    return message + "\n";
}

// Count each defining field once, regardless of how many children inherit
// the same contract or override its default.
Words owners(const Rulebook& rules, const std::string& key) {
    Words result;
    const auto& definitions = rules.catalog.definitions();
    for (const auto& [name, type] : definitions) {
        if (!type.schema.count(key) || !rules.catalog.instantiable(name)) continue;
        const auto parent = definitions.find(type.parent);
        if (parent != definitions.end() && parent->second.schema.count(key)) continue;

        result.push_back(name + "." + key);
    }
    return result;
}

Words spellings(const World& world, const std::string& name, const std::string& model) {
    const auto& rules = world.rules();
    const auto target = folded(name);
    const auto dot = target.rfind('.');
    const auto owner = target.substr(0, dot);
    Words exact, prefixes;
    const auto offer = [&](const std::string& candidate, const std::string& type) {
        const auto key = folded(candidate);
        if (key == target && candidate != name) exact.push_back(candidate);
        if (key.size() > target.size() && key.find(target) == 0) prefixes.push_back(candidate);
        if (dot == std::string::npos || key != owner || !rules.catalog.instantiable(type)) return;

        for (const auto& [field, contract] : rules.catalog.definition(type).schema) {
            if (folded(field) != target.substr(dot + 1)) continue;
            const auto path = candidate + "." + field;
            if (path != name) exact.push_back(path);
        }
    };

    if (!model.empty() && dot != std::string::npos) {
        offer(name.substr(0, dot), model);
        if (!exact.empty()) return exact;
    }
    for (const auto& [key, entry] : rules.symbols.all()) {
        if (entry.defined() && key.front() != ';') offer(key, key);
    }
    for (const auto& [id, instance] : world.instances()) offer(id.name, instance.definition);
    for (const auto& [key, binding] : world.bindings()) offer(key, {});

    auto& result = exact.empty() ? prefixes : exact;
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    if (result.size() > 5) result.resize(5);
    return result;
}

} // namespace

std::string alternatives(const World& world, const std::string& name, bool addressed,
                         const std::string& model) {
    if (identifier(name)) {
        const auto fields = owners(world.rules(), name);
        if (!addressed && fields.size() == 1) return named(world, fields.front(), true);
        if (!fields.empty()) return choices(say("FieldOwners", {name}), fields);
    }

    auto matches = spellings(world, name, model);
    auto message = say(addressed ? "UnknownAddress" : "UnknownName", {name});
    if (matches.empty()) return message + " " + say("BrowseWorld") + "\n";

    if (folded(matches.front()) == folded(name)) message += " " + say("CaseSensitive");
    if (addressed) {
        for (auto& match : matches) match = "@" + match;
    }
    return choices(message, matches);
}

} // namespace strix::inspection::reading
