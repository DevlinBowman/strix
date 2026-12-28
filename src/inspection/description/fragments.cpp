// Parse free expressions against a lexical scope without requesting the current value of any name.
#include "inspection/description/reading.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

namespace strix::inspection::reading {
namespace {

std::string boundType(const World& world, const std::string& name) {
    const auto found = world.bindings().find(name);
    if (found == world.bindings().end() || !found->second.fields.empty()) return {};

    const auto* value = std::get_if<Value>(&found->second.root);
    if (!value) return {};
    if (const auto* item = std::get_if<Scalar>(value)) {
        if (std::holds_alternative<std::string>(*item)) return "String";
        if (std::holds_alternative<Number>(*item)) return "Integer";
        return {};
    }
    if (std::holds_alternative<Ordered>(*value) || std::holds_alternative<NumberList>(*value) ||
        std::holds_alternative<InstanceList>(*value)) return "+";
    return {};
}

// Free names in a prompt fragment can be parameters from a declaration the user is reading.
// Bind them without requiring a value or running any part of the fragment.
Function fragment(const World& world, const std::string& text, bool predicate) {
    const auto& rules = world.rules();
    const Source at{"<describe>"};
    const Binding value{at, "->", text, {}};
    const auto words = expression::tokens(text, at);
    if (words.empty()) at.fail("expected an expression");

    Function body;
    expression::Scope scope;
    const auto input = [&](const std::string& name, const std::string& type = "") {
        if (!scope.emplace(name, body.nodes.size()).second) return;
        body.nodes.push_back({at, name, Kind::input, name, {}, type});
    };
    if (predicate) {
        body.output = "Boolean";
        body.subject = 0;
        input("_");
    }

    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto& word = words[i];
        if (word == "_") input(word);
        if (!symbol(word) || library::qualified(word) || expression::infix(word) || word == "not") continue;
        if (rules.functions.count(word)) continue;

        const auto path = world.address(word);
        const bool known = path.kind != Address::Kind::unresolved;
        if (predicate) continue;
        if (!known && i + 1 < words.size() && words[i + 1] == "(") continue;
        if (!known && i == 0 && words.size() > 1 && !expression::infix(words[1]) && words[1] != ".") continue;

        const auto root = known ? path.root : word.substr(0, word.find('.'));
        input(root, boundType(world, root));
    }

    body.result = expression::parse(body, scope, rules.symbols, value);
    for (auto& node : body.nodes) {
        if (node.kind == Kind::reference && node.type.empty()) node.type = boundType(world, node.text);
        if (node.kind != Kind::call) continue;

        const auto function = rules.functions.find(node.text);
        if (function != rules.functions.end()) node.type = function->second.output;
        else if (const auto* operation = library::find(node.text)) node.type = operation->signature.output;
    }
    return body;
}

} // namespace

std::string expressionSentence(const World& world, const std::string& text) {
    const auto body = fragment(world, text, false);
    const auto& node = body.nodes.at(body.result);
    const bool test = node.text == "not" || node.text == "and" || node.text == "or" ||
                      node.text == "==" || node.text == "!=" || node.text == ">" ||
                      node.text == "<" || node.text == ">=" || node.text == "<=";
    return say(test ? "AskCondition" : "ReadExpression", {phrase(body, body.result)});
}

std::string expressionText(const World& world, const std::string& text, bool predicate, bool* usesSubject) {
    const auto body = fragment(world, text, predicate);
    if (usesSubject) {
        *usesSubject = body.result == body.subject || !body.parameters.empty();
        for (const auto& node : body.nodes) {
            for (const auto slot : node.inputs) {
                if (slot == body.subject) *usesSubject = true;
            }
        }
    }

    return phrase(body, body.result);
}

} // namespace strix::inspection::reading
