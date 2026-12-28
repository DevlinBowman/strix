// Keep the selected operation, its performer and each written argument together.
// An explicit hole is distinct from leaving out an argument.
#pragma once

#include "language/catalog.hpp"

#include <optional>

namespace strix {

struct Operation {
    std::string name;
    InstanceId actor = {};
    std::string slot = {};

    std::string address() const {
        return slot.empty() ? name : actor.name + "." + slot;
    }

    bool operator==(const Operation& other) const {
        return name == other.name && actor == other.actor && slot == other.slot;
    }
};

using Positions = std::vector<std::optional<Scalar>>;

struct Application::Data {
    Operation operation;
    Positions inputs;

    bool open() const;
    Ordered supplied(const Source& at) const;
};

struct RecordedAction::Data {
    Application request;
    Ordered inputs;
    Ordered changes;
    Ordered reason;

    Value answer(const std::string& query, const Source& at) const;
};

Application application(Operation head, Positions inputs);
const Application& specified(const Value& value, const Source& at);
std::string spelling(const Application& request);
std::string spelling(const RecordedAction& occurrence);

} // namespace strix
