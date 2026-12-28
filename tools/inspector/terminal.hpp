// Expose the terminal browser and its plain-text output fallback to the CLI.
#pragma once

#include "application/session/log.hpp"

namespace strix {

void browse(World& world, const ShowInstance& show, std::shared_ptr<InputLog> log = {},
            const Report& opening = {});

} // namespace strix
