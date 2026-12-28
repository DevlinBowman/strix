// Convert authored positions into the existing search and execution inputs.
// The runtime remains the only owner of admission, effects and publication.
#pragma once

#include "discovery/operations/match.hpp"

namespace strix::actions {

Pattern pattern(const World& world, const Application& held, const Source& at);
ActionRequest complete(const World& world, const Application& held, const Source& at);
Application hold(const ActionRequest& input);
RecordedAction retain(const ActionRequest& input, const Invocation& result);
Value evidence(const World& world, const Application& held, const std::string& query, const Source& at);

} // namespace strix::actions
