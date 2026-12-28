// Parse an expression within a known lexical scope. Reuse literal tokenization
// for terminal arguments so a quoted string has one spelling in both places.
#pragma once

#include "language/catalog.hpp"

#include <optional>

namespace strix::expression {

void group(std::vector<Binding>& bindings);
bool argumentStart(const std::string& token);
bool infix(const std::string& token);
bool applicationQuery(const std::string& token);
struct ExecutionForm {
    Binding operand;
    std::string result;
};

std::optional<ExecutionForm> execution(const std::string& text, const Source& at);
std::vector<std::string> operands(const Binding& source, const Symbols& symbols);
std::vector<std::string> tokens(const std::string& text, const Source& at,
                                std::vector<std::size_t>* offsets = nullptr);
Slot parse(Function& function, const Scope& scope, const Symbols& symbols, const Binding& binding,
           std::optional<Slot>* assignment = nullptr);

} // namespace strix::expression
