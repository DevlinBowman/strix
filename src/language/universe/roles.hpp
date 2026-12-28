// A role links a subject and a computation to the declarations that use them.
// Resolution stores binding keys. The original catalog owns the function references.
#pragma once

#include "frontend/read.hpp"

#include <map>
#include <string>
#include <vector>

namespace strix::strata {

enum class Effect { membership, update, guarantee };

struct Role {
    Effect effect;
    std::string subject;
    std::string expression;
    std::string result = {};
    std::string guard = {};
    Source at = {};
};

using Roles = std::map<std::string, Role>;

// Only subject-preserving refinements occur here. The models and expressions
// stay in the catalog and the rulebook, addressed by their original names.
struct Selection {
    std::string model;
    std::vector<std::string> filters;
    std::string action;
    std::vector<std::string> alternatives = {};
};

struct Impact {
    std::string selector;
    std::vector<std::string> actions;
};

} // namespace strix::strata
