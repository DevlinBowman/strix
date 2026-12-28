// Retain the resolved field location until the caller selects its owner, key or contents.
#include "interpreter/functions/frame.hpp"
#include "language/relations/location.hpp"
#include "interpreter/relations/match.hpp"
#include "frontend/requests.hpp"

namespace strix::expression {

Value Frame::relation(const Node& node, std::size_t depth) {
    const auto endpoint = [&](Slot slot) -> std::optional<Scalar> {
        if (function.nodes[slot].kind == Kind::hole) return {};
        return single(slot, depth);
    };

    const auto source = endpoint(node.inputs.front());
    const auto target = endpoint(node.inputs.back());
    const auto& context = engine.context;
    const ReadSite site{&node.at, engine.reads};
    Value answers;
    if (context.world) {
        answers = context.world().related(source, node.text, target, site);
    } else {
        if (!source || !std::holds_alternative<Reference>(*source)) {
            node.at.fail("no World for " + node.text, "Indeterminate", Phase::runtime);
        }

        const relations::Reader links{context, site};
        relations::Search search{links, node.text, target};
        search.inspect(*source);
        answers = relations::answer(std::move(search.rows), node.text, true, target.has_value());
    }

    normalizeSequence(answers, node.at);
    return answers;
}

Value Frame::projection(const Node& node, std::size_t depth) {
    auto slot = node.inputs.front();
    const auto& value = read(slot, depth);
    while (function.nodes[slot].kind == Kind::local) slot = function.nodes[slot].inputs.front();

    const auto& source = function.nodes[slot];
    Location target{Atom{source.text}, {}, value};
    const auto alias = locations.find(slot);
    if (alias != locations.end()) {
        target.owner = alias->second.owner;
        target.field = alias->second.field;
    }
    if (source.kind == Kind::field) {
        const auto& parent = read(source.inputs.front(), depth);
        if (std::holds_alternative<Ordered>(parent)) {
            target = Location{single(slot, depth)};
        } else {
            target.owner = single(source.inputs.front(), depth);
            target.field = source.text;
        }
    }

    const auto path = source.kind == Kind::field ? function.fieldPath(source) : source.text;
    Request query{path, node.text.substr(1), {}};
    if (node.text == "?has") query.argument = function.nodes[node.inputs.back()].text;
    return engine.context.projectValue(query, target);
}

} // namespace strix::expression
