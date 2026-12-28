// Carry linked rules and deferred opening requests without allocating a live World.
#pragma once

#include "language/rules/rules.hpp"

namespace strix {

struct Program {
    std::shared_ptr<const Rulebook> rules;
    Document opening;
    std::vector<Binding> subjects = {};
    std::vector<Binding> output = {};
};

} // namespace strix
