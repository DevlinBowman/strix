// Expand independent fields into ordinary opening requests before expressions
// link. Generated IDs participate in the same lookup as authored IDs.
#include "compiler/declarations/collect.hpp"
#include "language/ranges/range.hpp"
#include "interpreter/evaluation.hpp"

#include <set>

namespace strix {
namespace {

struct Axis {
    std::size_t index;
    NumberList values;
};

std::string identity(const Declaration& item) {
    std::string result;
    const auto& pattern = item.name;
    for (std::size_t i = 0; i < pattern.size();) {
        if (pattern[i] != '{') {
            result += pattern[i++];
            continue;
        }

        const auto end = pattern.find('}', i + 1);
        if (end == std::string::npos) item.at.fail("unclosed field in " + pattern);
        const auto token = pattern.substr(i + 1, end - i - 1);
        const auto key = token.substr(0, token.find(':'));
        if (!identifier(key)) item.at.fail("invalid identity field " + token);

        const auto& field = required(item, key);
        const auto value = number(field.value, field.at);
        if (token == key) {
            result += std::to_string(value);
        } else if (token == key + ":A") {
            if (value < 1 || value > 26) field.at.fail("letter index must be in 1 .. 26");
            result += static_cast<char>('A' + value - 1);
        } else {
            item.at.fail("unknown identity format " + token);
        }
        i = end + 1;
    }

    if (!symbol(result)) item.at.fail("invalid generated identity " + result);
    return result;
}

void expand(Declaration item, const Endpoint& lookup, Document& result) {
    std::vector<Axis> axes;
    std::size_t count = 1;
    for (std::size_t index = 0; index < item.bindings.size(); ++index) {
        const auto& field = item.bindings[index];
        const auto range = readRange(field.value, field.at);
        if (!range) continue;

        auto values = enumerate(*range, lookup);
        if (count > rangeLimit / values.size()) field.at.fail("opening exceeds 100000 instances");
        count *= values.size();
        axes.push_back({index, std::move(values)});
    }

    const bool pattern = item.name.find('{') != std::string::npos;
    if (axes.empty() && !pattern) {
        result.push_back(std::move(item));
        return;
    }
    if (count > 1 && item.name != "_" && !pattern) {
        item.at.fail("multiple instances need _ or an identity pattern");
    }

    std::set<std::string> generated;
    for (std::size_t row = 0; row < count; ++row) {
        auto request = item;
        auto position = row;
        for (const auto& axis : axes) {
            auto& field = request.bindings[axis.index];
            field.value = std::to_string(axis.values[position % axis.values.size()]);
            position /= axis.values.size();
        }

        if (pattern) {
            request.name = identity(request);
            if (!generated.insert(request.name).second) item.at.fail("duplicate generated identity " + request.name);
        }
        result.push_back(std::move(request));
    }
}

} // namespace

void expandOpenings(Module& module) {
    std::optional<Catalog> catalog;
    const auto lookup = [&](const std::string& path, const Source& at) {
        if (!catalog) {
            module.symbols.resolve();
            // Range endpoints need definition fields before the Universe
            // has classified ordered action bodies as expressions.
            catalog = Catalog::linkData(module);
        }

        const auto address = module.symbols.address(path);
        if (address.kind != Address::Kind::definition || address.fields.empty()) {
            at.fail("expected an integer definition field at @" + path);
        }

        Scalar value = Reference{address.root};
        const Evaluation context{module.functions, *catalog, module.symbols};
        for (const auto& field : address.fields) {
            const auto member = context.member(value, field);
            if (!member || !std::holds_alternative<Scalar>(*member)) at.fail("missing scalar at @" + path);
            value = std::get<Scalar>(*member);
        }
        const auto* bound = std::get_if<Number>(&value);
        if (!bound) at.fail("expected an integer at @" + path);
        return *bound;
    };

    Document result;
    for (auto& item : module.opening) expand(std::move(item), lookup, result);
    module.opening = std::move(result);
    for (const auto& item : module.opening) module.symbols.observe(item, module.bindings);
}

} // namespace strix
