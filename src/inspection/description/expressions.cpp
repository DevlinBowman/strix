// Read the parser's operand graph in place. References to locals and calls stay named, including recursive calls.
#include "inspection/description/reading.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

namespace strix::inspection::reading {
namespace {

std::string position(const std::string& value) {
    if (value == "1") return say("FirstPosition");
    if (value == "-1") return say("LastPosition");
    if (value == "-2") return say("PenultimatePosition");
    return say("Position", {value});
}

std::string index(const Words& values, bool text) {
    if (values.size() == 3) {
        if (values[1] == "1" && values[2] == "0") return say("TextPrefix", {values[0]});
        return say(text ? "TextRange" : "EntryRange", {values[0], position(values[1]), position(values[2])});
    }

    if (text) return say("CharacterAt", {values[0], position(values[1])});
    if (values[1] == "-1") return say("LastEntry", {values[0]});
    if (values[1] == "1") return say("FirstEntry", {values[0]});
    return say("EntryAt", values);
}

std::string operand(const Function& body, Slot slot, Kind parent) {
    const auto& node = body.nodes.at(slot);
    auto value = phrase(body, slot);

    // English infix phrases have no reliable precedence. Keep nested operations grouped.
    if (node.kind == Kind::ordered && parent == Kind::ordered) return say("Group", {value});
    const bool operation = node.kind == Kind::binary || node.kind == Kind::call;
    if (operation && (parent != Kind::binary || node.kind == Kind::binary)) return say("Group", {value});
    return value;
}

} // namespace

std::string phrase(const Function& body, Slot slot) {
    const auto& node = body.nodes.at(slot);
    const auto& name = node.text;
    if (slot == body.subject) return name == "_" ? say("Subject") : name;
    if (node.kind == Kind::input) {
        if (name.front() == '^') return say("Membership", {name.substr(1)});
        if (name == "_") return say("CurrentEntry");
        return name;
    }
    if (node.kind == Kind::literal || node.kind == Kind::local) return name;
    if (node.kind == Kind::hole) return "_";
    if (node.kind == Kind::application) return say("SpecifiedAction", {name});
    if (node.kind == Kind::reference || node.kind == Kind::instance) return "@" + name;
    if (node.kind == Kind::contract) return "^" + name;
    if (node.kind == Kind::missing) return say("MissingResult");

    Words args;
    for (const auto child : node.inputs) args.push_back(operand(body, child, node.kind));

    if (node.kind == Kind::successor) return say("ProjectAction", {args.back(), args.front()});
    if (node.kind == Kind::relation) return say("ProposedLink", {name, args.front(), args.back()});
    if (node.kind == Kind::projection) {
        const auto key = args.size() == 2 ? body.nodes.at(node.inputs.back()).text : "";
        return project(Request{"", name.substr(1), key}, args.front());
    }
    if (node.kind == Kind::inquiry) {
        if (name != "?") return project(Request{"", name.substr(1), ""}, args.front());
        const auto& held = body.nodes.at(node.inputs.front());
        for (const auto slot : held.inputs) {
            if (body.nodes.at(slot).kind == Kind::hole) return say("CompleteActions", args);
        }
        return say("CheckAction", args);
    }
    if (node.kind == Kind::parent) return say("ParentTraversal", args);
    if (node.kind == Kind::field) {
        if (body.subject == node.inputs.front()) return say("SubjectProperty", {name});
        return say("Traversal", {name, args.front()});
    }
    if (node.kind == Kind::ordered) return ordered(args);
    if (node.kind == Kind::index) return index(args, body.nodes.at(node.inputs.front()).type == "String");
    if (node.kind == Kind::binary && name == "+") {
        const auto& left = body.nodes.at(node.inputs[0]).type;
        const auto& right = body.nodes.at(node.inputs[1]).type;
        if (left == "String" || node.type == "String") return say("Concatenation", args);
        if (left.find('+') == 0 || node.type.find('+') == 0) {
            if (right.empty()) return say("Combine", args);
            return say(right.front() == '+' ? "SequenceJoin" : "Append", args);
        }
        if (left.empty() && right.empty() && node.type.empty()) return say("Combine", args);
    }
    if (node.kind == Kind::binary) return binary(name, args);
    if (node.kind == Kind::unary) {
        if (name == "not") return say("Negation", args);
        if (name == "-") return say("Negative", args);

        const auto& input = body.nodes.at(node.inputs.front());
        return say(input.type == "String" ? "TextCount" : "EntryCount", args);
    }
    if (node.kind == Kind::call) {
        if (args.empty()) return say("EmptyCall", {name});
        return say("FunctionCall", {name, join(args)});
    }
    node.at.fail("unsupported expression reading " + name, "Unsupported");
}

} // namespace strix::inspection::reading
