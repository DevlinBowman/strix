// Store one expression graph per function. Local names refer to slots in that
// graph so source order and per-call evaluation order can differ.
#pragma once

#include "frontend/read.hpp"

#include <map>
#include <optional>

namespace strix {

namespace expression {

using Slot = std::size_t;
using Scope = std::map<std::string, Slot>;

enum class Kind {
    input, local, literal, reference, instance, parent, field, call, unary, binary, ordered, index, choice, missing,
    application, hole, inquiry, successor, relation, projection, contract
};

struct Node {
    Source at;
    std::string site;
    Kind kind;
    std::string text;
    std::vector<Slot> inputs = {};
    std::string type = {};
    bool addressed = false;
    bool refined = false; // A required membership guarantees this field's type.
    std::optional<Slot> callee = {}; // A reference supplied as data uses the same call contract.

    bool mayBeLive() const { return kind != Kind::reference && kind != Kind::parent; }
};

struct Parameter {
    Slot slot;
    bool live;
    bool open;
    // The input node carries the guaranteed schema. This additional
    // requirement is checked against the instance supplied to this call.
    std::string membership = {};
};

// A reused parameter has one node but can appear in many source positions.
// Keep the original operand and its resolved slot together for inspection.
struct Occurrence {
    std::size_t line;
    std::size_t offset;
    std::size_t length;
    Slot slot;
    bool indirectCall = false; // This use invokes a stored value. Other uses of the same slot may just read it.
};

// A mutation pairs a writable field with a result in the shared invocation graph.
struct Mutation {
    Slot destination;
    Slot result;
    bool assignment;
};

struct Step {
    enum Acceptance { required, attempt, first };
    Slot result;
    Acceptance acceptance;
};

struct Function {
    Source at;
    std::string name;
    std::vector<Parameter> parameters;
    std::vector<Node> nodes;
    Slot result = 0;
    std::string output;
    std::optional<Slot> subject = {};
    std::vector<Occurrence> occurrences;
    std::vector<Mutation> mutations = {};
    std::vector<Step> steps = {};

    bool action() const { return !mutations.empty() || !steps.empty(); }

    const std::string& callName(const Node& call) const {
        return call.callee ? nodes[*call.callee].type : call.text;
    }

    std::string fieldPath(const Node& field) const {
        auto path = field.text;
        const auto* member = &field;
        while (member->kind == Kind::field || member->kind == Kind::parent) {
            const auto input = member->inputs.front();
            if (input == subject) return path;

            member = &nodes[input];
            path = member->text + "." + path;
        }
        return field.addressed ? "@" + path : path;
    }

    std::string arityError() const {
        const auto count = parameters.size();
        return name + " expects " + std::to_string(count) + (count == 1 ? " argument" : " arguments");
    }
};

} // namespace expression

using Functions = std::map<std::string, expression::Function>;

} // namespace strix
