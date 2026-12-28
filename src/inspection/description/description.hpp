// Offer the same read-only source descriptions to terminal, browser and embedded hosts.
#pragma once

#include "runtime/world.hpp"

namespace strix::inspection {

std::string describe(const World& world, const std::string& input);
std::string describeSource(const Rulebook& rules, const Document& items, const Functions& functions,
                           const Source& first, std::size_t last);
const Document& readingDefinitions();
const std::map<std::string, std::string>& symbolReadings();
const Declaration* nativeDeclaration(const std::string& address);

} // namespace strix::inspection
