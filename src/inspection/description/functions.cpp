// Pair each authored block with its compiled result. Preserve input openness, local order and branch scope.
#include "inspection/description/reading.hpp"

namespace strix::inspection::reading {

std::string parameter(const Binding& field, const Rulebook& rules) {
    const bool marked = field.key.front() == ';';
    const auto start = marked ? field.key.find_first_not_of(" \t", 1) : 0;
    if (start == std::string::npos) field.at.fail("expected a live name");
    const auto name = field.key.substr(start);
    const bool live = field.live || marked;
    if (field.value == "_") {
        if (field.ordered) return say("OpenOrderedParameter", {name});
        return say(live ? "OpenLiveParameter" : "OpenParameter", {name});
    }

    const auto type = field.value.substr(1);
    if (field.ordered) return say("OrderedParameter", {name, type});
    if (!live) return say("Parameter", {name, type});

    const auto membership = rules.performs(type, strata::Effect::membership);
    return say(membership ? "MembershipParameter" : "LiveParameter", {name, type});
}

std::string signature(const Declaration& item) {
    const auto& result = item.result;
    if (result == "_") return say("InferredFunctionDefinition", {item.name});
    if (result == "+ _") return say("OpenOrderedFunction", {item.name});
    if (result.front() == '+') return say("OrderedFunction", {item.name, result.substr(3)});
    return say("FunctionDefinition", {item.name, result.substr(1)});
}

namespace {

struct Block {
    Writer& out;
    const Function& body;

    void write(const std::vector<Binding>& fields, Slot result, int depth) const {
        for (const auto& field : fields) {
            if (depth == 1 && out.only && out.only != &field) continue;
            if (field.key == "->") {
                value(field, result, depth, "Return");
                continue;
            }

            const auto& node = binding(field);
            if (node.kind == Kind::input) {
                out.line(depth, parameter(field, out.rules));
                out.notes(depth + 1, field.annotations);
            } else {
                value(field, node.inputs.at(0), depth, "Local");
            }
        }
    }

    const expression::Node& binding(const Binding& field) const {
        for (const auto& node : body.nodes) {
            if (node.kind != Kind::input && node.kind != Kind::local) continue;
            if (node.at.line == field.at.line && (node.text == field.key || field.key.front() == ';')) return node;
        }
        field.at.fail("missing function binding " + field.key, "Unsupported");
    }

    void value(const Binding& field, Slot slot, int depth, const std::string& role) const {
        const auto& node = body.nodes.at(slot);
        const bool block = !field.ordered && !field.entries.empty();
        Words args;
        if (role == "Local") args.push_back(field.key);

        if (node.kind == Kind::missing && !block) {
            out.line(depth, say("MissingResult"));
        } else if (!block) {
            args.push_back(field.original.empty() ? phrase(body, slot) : field.original);
            out.line(depth, say(role == "Local" ? "LocalBinding" : role, args));
        } else {
            out.line(depth, say(role + "Block", args));
        }

        out.notes(depth + 1, field.annotations);
        if (!block) return;
        if (field.entries.front().key != "if") return write(field.entries, slot, depth + 1);

        const Words parts = role == "Return" && field.entries[1].entries.empty() && field.entries[2].entries.empty()
            ? Words{"Condition", "ReturnThen", "ReturnElse"}
            : Words{"Condition", "Consequent", "Otherwise"};
        for (std::size_t i = 0; i < parts.size(); ++i) {
            value(field.entries.at(i), node.inputs.at(i), depth + 1, parts[i]);
        }
    }
};

} // namespace

void Writer::function(const Declaration& item, const Function& body) {
    line(0, signature(item));
    notes(1, item.annotations);
    Block{*this, body}.write(item.bindings, body.result, 1);
}

} // namespace strix::inspection::reading
