// Convert one-based Strix graph rows to the native engine's zero-based slots.
// Validate the shape and references while preserving the types inferred in Strix.
#include "program.hpp"

#include "frontend/source/strings.hpp"

#include <limits>

namespace bootstrap {
using namespace strix;
using expression::Kind;
using expression::Node;
using expression::Slot;

namespace {

const Ordered& row(const Scalar& item) {
    const auto* nested = std::get_if<Nested>(&item);
    if (!nested || !nested->data) throw std::runtime_error("expected an ordered row");
    return nested->data->items;
}

const std::string& word(const Scalar& item) {
    const auto* text = std::get_if<std::string>(&item);
    if (!text) throw std::runtime_error("expected text");
    return *text;
}

std::string type(const Scalar& item) {
    const auto& name = word(item);
    return name == "_" ? "" : name;
}

Slot slot(const Scalar& item, std::size_t count) {
    const auto* index = std::get_if<Number>(&item);
    if (!index || *index < 1 || static_cast<std::size_t>(*index) > count) {
        throw std::runtime_error("slot outside the function graph");
    }
    return static_cast<Slot>(*index - 1);
}

struct Instruction {
    Kind kind;
    std::size_t minimum;
    std::size_t maximum;
};

Node decode(const Ordered& fields, const Source& at, std::size_t count) {
    const auto& tag = word(fields.at(0));
    const auto& operand = fields.at(1);
    if (tag == "Atom") return {at, "->", Kind::literal, word(operand), {}, tag};
    if (tag == "String") return {at, "->", Kind::literal, quoteText(word(operand)), {}, tag};
    if (tag == "Integer") return {at, "->", Kind::literal, std::to_string(std::get<Number>(operand)), {}, tag};
    if (tag == "Boolean") return {at, "->", Kind::literal, std::get<bool>(operand) ? "true" : "false", {}, tag};

    constexpr auto any = std::numeric_limits<std::size_t>::max();
    static const std::map<std::string, Instruction> instructions{
        {"local", {Kind::local, 1, 1}},
        {"unary", {Kind::unary, 1, 1}},
        {"binary", {Kind::binary, 2, 2}},
        {"choice", {Kind::choice, 3, 3}},
        {"index", {Kind::index, 2, 3}},
        {"ordered", {Kind::ordered, 0, any}},
        {"call", {Kind::call, 0, any}},
        {"reference", {Kind::reference, 0, 0}},
        {"projection", {Kind::projection, 1, 1}},
        {"relation", {Kind::relation, 2, 2}},
        {"hole", {Kind::hole, 0, 0}},
    };

    const auto found = instructions.find(tag);
    if (found == instructions.end()) throw std::runtime_error("unknown instruction " + tag);

    const auto& spec = found->second;
    const auto& inputs = row(fields.at(2));
    if (inputs.size() < spec.minimum || inputs.size() > spec.maximum) {
        throw std::runtime_error("wrong operand count for " + tag);
    }

    Node node{at, "->", spec.kind, word(operand)};
    for (const auto& input : inputs) node.inputs.push_back(slot(input, count));

    if (node.kind == Kind::call && std::get<Number>(fields.at(3)) != 0) {
        node.callee = slot(fields.at(3), count);
    }

    if (node.kind == Kind::local) node.site = node.text;
    return node;
}

expression::Function function(const Ordered& declaration) {
    expression::Function body;
    body.name = word(declaration.at(0));
    const auto line = std::get<Number>(declaration.at(5));
    if (line <= 0) throw std::runtime_error("missing function location");

    body.at = {word(declaration.at(6)), static_cast<std::size_t>(line)};
    body.output = type(declaration.at(3));

    const auto& parameters = row(declaration.at(1));
    const auto& nodes = row(declaration.at(2));
    const auto& types = row(declaration.at(7));
    const auto count = parameters.size() + nodes.size();
    if (types.size() != count) throw std::runtime_error("wrong type count in " + body.name);

    body.result = slot(declaration.at(4), count);
    body.nodes.reserve(count);

    for (const auto& value : parameters) {
        const auto& parameter = row(value);
        const auto& name = word(parameter.at(0));
        const auto requirement = type(types.at(body.nodes.size()));
        if (requirement != type(parameter.at(1))) throw std::runtime_error("inconsistent input in " + body.name);

        body.parameters.push_back({body.nodes.size(), false, std::get<bool>(parameter.at(2))});
        body.nodes.push_back({body.at, name, Kind::input, name, {}, requirement});
    }

    for (const auto& entry : nodes) {
        auto node = decode(row(entry), body.at, count);
        const auto requirement = type(types.at(body.nodes.size()));
        if (!node.type.empty() && node.type != requirement) throw std::runtime_error("mistyped literal in " + body.name);

        node.type = requirement;
        body.nodes.push_back(std::move(node));
    }
    return body;
}

} // namespace

Program load(const Ordered& graph) {
    if (word(graph.at(0)) != "Program") throw std::runtime_error("expected a linked program");

    Module module;
    for (const auto& entry : row(graph.at(1))) {
        auto body = function(row(entry));
        const auto name = body.name;
        if (!module.functions.emplace(name, std::move(body)).second) {
            throw std::runtime_error("duplicate function " + name);
        }
        module.symbols.declareQuery(name);
    }
    return Program(std::move(module));
}

} // namespace bootstrap
