// Recognize a library output call at file scope or at the end of an iterator.
#pragma once

#include "frontend/read.hpp"

#include <optional>

namespace strix {

std::optional<Binding> outputStatement(const std::string& text, const Source& at);

} // namespace strix
