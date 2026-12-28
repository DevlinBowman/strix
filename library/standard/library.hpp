// Describe language services independently of the authored Universe and World.
// Pure calls share function signatures with Strix expressions. Output stays with the host.
#pragma once

#include "language/values.hpp"

namespace strix::library {

using Arguments = std::vector<Value>;
using Native = Value (*)(const Arguments&, const Source&);

enum class Output { none, line, inlineText };

struct Operation {
    expression::Function signature;
    Native invoke;
    Output output = Output::none;
};

using Registry = std::map<std::string, Operation>;

const Registry& operations();
const std::map<std::string, NativeType>& declarations();
std::string signature(const Operation& operation);
const Operation* find(const std::string& name);
std::optional<Reference> identity(const std::string& name);
const std::map<std::string, Definition>& modules();
std::string canonical(const std::string& name);
bool qualified(const std::string& name);
bool output(const std::string& name);
std::string annotation(const std::string& type);
std::string describe(const std::string& name);

} // namespace strix::library
