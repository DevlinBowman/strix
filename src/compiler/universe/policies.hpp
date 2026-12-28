// Classify an attached function before its role can be used in a World.
#pragma once

#include "interpreter/evaluation.hpp"

namespace strix::strata {

Atom policyRole(const Evaluation& universe, bool writes, const std::string& function);

} // namespace strix::strata
