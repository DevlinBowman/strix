// Identify live captures and supply locators for a value or a filter compiled in this World.
#include "runtime/world.hpp"
#include "compiler/expressions/inline.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

#include <algorithm>
#include <set>

namespace strix {

static std::vector<Binding> capturesFor(const World& world, const Evaluation& context, const Binding& entry,
                                        const std::vector<std::string>& tokens, bool standalone) {
    std::vector<Binding> fields;
    const auto query = std::find(tokens.begin(), tokens.end(), "?") != tokens.end();
    const auto projection = std::find(tokens.begin(), tokens.end(), "=>") != tokens.end();
    std::set<std::string> seen;
    for (const auto& token : tokens) {
        if (library::qualified(token)) continue;
        const bool addressed = token.front() == '@';
        if (!addressed && !standalone && !query && !projection) continue;

        const auto name = addressed ? token.substr(1) : token;
        if (!addressPath(name)) continue;

        const auto path = world.address(name);
        const auto& root = path.root;
        const bool instance = path.kind == Address::Kind::instance;
        const bool supplied = instance && (!addressed || !world.rules().symbols.find("; " + root));
        if (!supplied && path.kind != Address::Kind::local) continue;
        if (!seen.insert(root).second) continue;

        // Link a population by its known shape. Other live calculations can
        // change shape, so let the consuming expression constrain them.
        if (path.kind == Address::Kind::local) {
            const auto& subject = world.bindings().at(root);
            if (!std::holds_alternative<Value>(subject.root)) {
                Binding input{entry.at, root, "_", {}};
                input.ordered = std::holds_alternative<Population>(subject.root);
                fields.push_back(std::move(input));
                continue;
            }
        }

        auto value = world.resolve(root).contents(root);
        const auto* item = std::get_if<Scalar>(&value);
        const bool sequence = sequenceValue(value);
        if (!item && !sequence) {
            entry.at.fail("expected one value at @" + root, "InvalidOperand", Phase::runtime);
        }

        const auto* ref = item ? std::get_if<Reference>(item) : nullptr;
        const bool localType = !ref || (!ref->selected && ref->layer == Layer::world);
        const auto type = item && localType ? "^" + context.typeOf(*item, entry.at) : "_";
        Binding input{entry.at, root, type, {}};
        input.ordered = sequence;
        fields.push_back(std::move(input));
    }
    return fields;
}

InlineExpression World::computation(const Binding& entry, const Scalar* current) const {
    const auto tokens = expression::tokens(entry.value, entry.at);
    auto fields = capturesFor(*this, evaluation(), entry, tokens, true);
    if (current) fields.push_back({entry.at, "_", "_", {}});

    InlineExpression result{compileValue(*book, entry, fields), {}};
    for (const auto& field : fields) {
        if (current && field.key == "_") {
            result.inputs.push_back([item = *current](const World&) { return Location{item}; });
        } else {
            result.inputs.push_back(locator(field.key));
        }
    }
    return result;
}

InlineExpression World::predicate(Symbols& symbols, const std::string& selector,
                                 const std::string& model, const Binding& filter) const {
    const auto tokens = expression::tokens(filter.value, filter.at);
    auto inputs = capturesFor(*this, evaluation(), filter, tokens, false);

    InlineExpression test{compilePredicate(*book, symbols, selector, model, filter, inputs), {}};
    for (const auto& field : inputs) test.inputs.push_back(locator(field.key));
    return test;
}

} // namespace strix
