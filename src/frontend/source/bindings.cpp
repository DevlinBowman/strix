// Identify bindings and concept lists independently of where the enclosing declaration will use them.
#include "frontend/relations/syntax.hpp"
#include "standard/library.hpp"

#include <algorithm>

namespace strix {

// Detach inspection statements before indexing aliases or linking declarations.
std::vector<Binding> takeOutput(Document& source) {
    std::vector<Binding> statements;
    for (auto& item : source) {
        if (!item.openingBindings) continue;

        auto& fields = item.bindings;
        const auto first = std::stable_partition(fields.begin(), fields.end(), [](const Binding& field) {
            return !library::output(field.key);
        });
        for (auto it = first; it != fields.end(); ++it) statements.push_back(std::move(*it));
        fields.erase(first, fields.end());
    }

    const auto empty = [](const Declaration& item) {
        return item.openingBindings && item.bindings.empty();
    };
    source.erase(std::remove_if(source.begin(), source.end(), empty), source.end());
    return statements;
}

// Only a whole sequence of concept references is a list. A predicate can
// also begin with ^Name and continue with an ordinary Boolean operation.
std::vector<std::string> conceptReferences(const std::string& value) {
    std::vector<std::string> names;
    std::size_t next = 0;
    while (next < value.size() && value[next] == '^') {
        const auto end = value.find_first_of(" \t|", next);
        const auto name = value.substr(next + 1, end - next - 1);
        if (!symbol(name)) return {};
        names.push_back(name);

        const auto bar = value.find_first_not_of(" \t", end);
        if (bar == std::string::npos) return names;
        if (value[bar] != '|') return {};
        next = value.find_first_not_of(" \t", bar + 1);
    }
    return {};
}

Binding readBinding(const Source& at, const std::string& text, bool function) {
    if (function && text.compare(0, 2, "->") == 0) {
        if (text.size() > 2 && text[2] != ' ' && text[2] != '\t') at.fail("expected a space after ->");
        const auto first = text.find_first_not_of(" \t", 2);
        return {at, "->", first == std::string::npos ? "" : text.substr(first), {}};
    }

    if (!function) {
        if (auto link = relationBinding(at, text)) return *link;
    }

    const auto colon = text.find(':');
    if (colon == std::string::npos || colon == 0) at.fail("expected key : value");

    const auto last = text.find_last_not_of(" \t", colon - 1);
    const auto key = text.substr(0, last + 1);
    const auto first = text.find_first_not_of(" \t", colon + 1);
    const auto value = first == std::string::npos ? "" : text.substr(first);
    return {at, key, value, {}};
}

const Binding& required(const Declaration& item, const std::string& key) {
    for (const auto& binding : item.bindings) {
        if (binding.key == key) return binding;
    }
    item.at.fail("missing " + key + " on " + item.name);
}

} // namespace strix
