// Deal validated lists into the same world that will own subsequent moves.
#pragma once

#include "runtime/world.hpp"

namespace practice {

strix::World start(const strix::Program& program, std::uint32_t seed);

} // namespace practice
