// Capture external operands once while reading a document, before any World can execute it.
#pragma once

#include "frontend/read.hpp"

namespace strix {

void capture(Document& document, const Providers& providers);
std::string captureExpression(std::string text, const Source& at, const Providers& providers = {});

} // namespace strix
