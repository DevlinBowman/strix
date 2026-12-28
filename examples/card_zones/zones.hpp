// Connect the game's Zone and Transfer declarations to ordered runtime collections.
#pragma once

#include "runtime/world.hpp"

namespace card_zones {

bool ownsCard(const strix::World& world, const strix::InstanceId& actor, const strix::InstanceId& card);
void prepareZones(strix::World& world, const std::vector<strix::InstanceId>& owners);

} // namespace card_zones
