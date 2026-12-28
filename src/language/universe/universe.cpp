// Expose the native clause types and policy bindings shared by compilers and hosts.
#include "language/universe/universe.hpp"

namespace strix::strata {

static constexpr auto sourceFile = "src/language/universe/universe.cpp";

const std::map<std::string, NativeType>& clauseTypes() {
    static const std::map<std::string, NativeType> types{
        {"Selector", {{sourceFile, __LINE__}, "Selects the subjects of a rule."}},
        {"Predicate", {{sourceFile, __LINE__}, "Tests a subject with a Boolean expression."}},
        {"Mutation", {{sourceFile, __LINE__}, "Assigns a Boolean or integer field, or adjusts an integer by an amount."}},
    };
    return types;
}

const expression::Function& Universe::policy(const std::string& name, const std::string& key) const {
    const auto& target = get<Reference>(role(name).values, key);
    return code.functions.at(target.name);
}

} // namespace strix::strata
