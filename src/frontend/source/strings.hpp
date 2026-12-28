// Keep captured text and inspector output safe to read back as one Strix string literal.
#pragma once

#include "frontend/read.hpp"

namespace strix {

std::string quoteText(const std::string& value);
std::string readText(const std::string& literal, const Source& at);

} // namespace strix
