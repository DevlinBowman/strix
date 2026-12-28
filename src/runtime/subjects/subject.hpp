// A subject keeps a root and the remaining path. Capturing replaces the
// path with its result, preserving a selected instance's world-local ID.
#pragma once

#include "language/relations/location.hpp"

#include <functional>
#include <memory>

namespace strix {

struct Subject;
class World;

// A calculation retains its inputs, while the World reading it supplies the current state.
using Derivation = std::function<Value(const World&)>;
using Locator = std::function<Location(const World&)>;

struct InlineExpression {
    expression::Function body;
    std::vector<Locator> inputs;

    bool followsWorld() const {
        using expression::Kind;
        for (const auto& node : body.nodes) {
            if (node.kind == Kind::inquiry || node.kind == Kind::successor || node.kind == Kind::relation) return true;
        }
        return false;
    }
};

using RelationshipEndpoint = std::variant<Scalar, std::shared_ptr<const Subject>>;

struct Question {
    std::optional<RelationshipEndpoint> source;
    std::string path;
    std::optional<RelationshipEndpoint> target;
    bool symmetric = false;
};

struct Population {
    std::string selector;
    std::optional<InstanceId> zone = {};
    std::optional<InstanceList> captured = {};
    std::vector<InlineExpression> predicates = {};
    Derivation source = {};

    static std::optional<InstanceList> individuals(Value& answer);
};

struct Lowest {
    Population population;
    std::string field;
};

struct Subject {
    std::variant<Value, Population, Lowest, Question, Derivation> root;
    std::vector<std::string> fields = {};
};

} // namespace strix
