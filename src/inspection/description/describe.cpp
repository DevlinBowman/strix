// Resolve the requested source before considering expressions. Never route a description to execution.
#include "inspection/description/reading.hpp"
#include "inspection/annotations.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"
#include "frontend/source/members.hpp"
#include "frontend/source/output.hpp"
#include "frontend/source/input.hpp"
#include "frontend/relations/syntax.hpp"
#include "language/universe/universe.hpp"

#include <sstream>

namespace strix::inspection {
namespace {

using reading::say;

std::string header(const World& world, const std::string& text, const Source& at) {
    const auto item = readHeader(at, text, 0);
    if (!item.result.empty()) return reading::signature(item) + "\n";
    if (!item.question.empty()) {
        const auto condition = reading::expressionText(world, item.question, true);
        return say("NamedFilter", {item.name, condition}) + "\n";
    }

    const auto& rules = world.rules();
    if (!item.instance && rules.roles().count(item.parent)) {
        if (item.anonymous()) return say("AnonymousDecision", {item.parent}) + "\n";

        const auto& type = rules.universe->module().definitions.at(item.parent);
        return reading::contract(type.annotations, item.name, say("Rule", {item.name, item.parent})) + "\n";
    }

    reading::Writer writer{rules};
    writer.declaration(item, rules.functions);
    return writer.text;
}

std::string statement(const World& world, const std::string& text, const Source& at) {
    reading::Writer writer{world.rules()};
    Declaration item{at, false, {}, {}, {}};
    Members members;
    if (members.child(item, at, text, 0)) {
        writer.notes(0, item.annotations);
        return writer.text;
    }

    item.result = "_";
    members.append(item, readBinding(at, text, true), 0);
    const auto& field = item.bindings.front();
    const auto& key = field.key;
    if (key == "->" || key == "if" || key == "then" || key == "else") {
        std::string role = "Return";
        if (key == "if") role = "Condition";
        if (key == "then") role = "Consequent";
        if (key == "else") role = "Otherwise";
        if (field.value.empty()) return say(role + "Block") + "\n";

        return say(role, {reading::expressionText(world, field.value)}) + "\n";
    }

    if (field.value == "_") return reading::parameter(field, world.rules()) + "\n";
    if (field.value.find('^') == 0 && symbol(field.value.substr(1))) {
        const auto type = field.value.substr(1);
        if (field.key.front() == ';') {
            const auto start = field.key.find_first_not_of(" \t", 1);
            if (start == std::string::npos) at.fail("expected a live name");
            return say("IndividualConstraint", {field.key.substr(start), type}) + "\n";
        }
        if (!field.ordered && world.rules().performs(type, strata::Effect::membership)) {
            return say("SelectionBinding", {key, type}) + "\n";
        }
        return say(field.ordered ? "SequenceConstraint" : "TypeConstraint", {field.key, type}) + "\n";
    }

    writer.statement(field);
    return writer.text;
}

} // namespace

std::string describe(const World& world, const std::string& input) {
    const auto first = input.find_first_not_of(" \t");
    if (first == std::string::npos) throw std::runtime_error("expected :describe <name or expression>");
    const auto text = input.substr(first, input.find_last_not_of(" \t") - first + 1);

    const auto meanings = reading::contexts(text);
    if (!meanings.empty()) return meanings;

    std::istringstream stream(text);
    std::string verb, name, extra;
    if (!(stream >> verb)) throw std::runtime_error("expected a symbol or expression");
    stream >> name >> extra;

    const Source at{"<describe>"};
    if (verb == "::" || (verb == ";" && extra.find('^') == 0)) return header(world, text, at);
    if (name.empty() && library::qualified(verb)) {
        const auto module = library::describe(verb);
        if (!module.empty()) return module;
    }
    if (library::output(verb)) {
        const auto output = outputStatement(text, at);
        reading::Writer writer{world.rules()};
        writer.statement(*output);
        return writer.text;
    }
    if (verb == ";" && !bindingInput(text)) {
        if (name.empty() || (!extra.empty() && stream >> verb)) throw std::runtime_error("expected ; id [field]");
        if (extra.empty()) return reading::opening(world, name);
        return say("ReadField", {extra, name}) + "\n";
    }

    if (verb.front() == '@' || verb.front() == '^') {
        if (const auto link = relationBinding(at, text)) return reading::relationship(*link, false) + "\n";
    }
    if (verb.front() == '@' && name.empty()) {
        if (annotationAddress(verb)) {
            const auto dot = verb.rfind('.');
            const auto type = verb[dot + 1] == '-' ? "metadata" : "classification";
            return say("AnnotationAddress", {type, verb.substr(dot + 2), verb.substr(0, dot)}) + "\n";
        }
        if (addressPath(verb.substr(1))) return reading::named(world, verb.substr(1), true);
    }

    if (bindingInput(text) || verb == "%" || verb == "->") return statement(world, text, at);
    if (verb.front() == '$') return say("ReadExpression", {say("External", {text})}) + "\n";
    if (const auto command = expression::execution(text, at)) {
        const auto operand = reading::expressionText(world, command->operand.value);
        if (command->result.empty()) return say("ExecuteAction", {operand}) + "\n";
        return say("RetainAction", {operand, command->result}) + "\n";
    }

    const auto words = expression::tokens(text, at);
    const bool identity = symbol(name) || (name.find('@') == 0 && symbol(name.substr(1)));
    if (verb.front() == '@' && words.size() == 2 && identity) {
        return say("Eligibility", {name, verb.substr(1)}) + "\n";
    }
    if (name.empty() && symbol(verb)) return reading::named(world, verb, false);
    if (world.rules().performs(verb, strata::Effect::update)) {
        return say("Invocation", {reading::action(world.rules(), verb, text.substr(verb.size()))}) + "\n";
    }
    if (const auto action = iteratorAction(world, verb); action && !action->slot.empty()) {
        return say("AssignedCall", {text, "@" + action->name, action->address()}) + "\n";
    }

    return reading::question(world, text) + "\n";
}

} // namespace strix::inspection
