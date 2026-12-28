// Keep relationship notation independent of the world that supplies its endpoints.
#pragma once

#include "frontend/read.hpp"
#include "language/symbols.hpp"

#include <optional>

namespace strix {

std::optional<Binding> relationBinding(const Source& at, const std::string& text);
std::string relationshipRoot(const std::string& left, const Source& at,
                             const std::function<Address(const std::string&)>& resolve);
bool externalBinding(const std::string& text);

} // namespace strix
