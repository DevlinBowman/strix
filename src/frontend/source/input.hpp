// A session can supply ordinary source or ask for the value of one unbound expression.
#pragma once

#include "frontend/read.hpp"

namespace strix {

using Input = std::variant<Document, Binding>;
Declaration readHeader(const Source& at, const std::string& text, std::size_t indent);
bool bindingInput(const std::string& text);
Input readInput(const std::string& text, const Providers& providers = {});

} // namespace strix
