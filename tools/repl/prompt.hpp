// Share the current session history when the user requests a different view.
#pragma once

#include "application/session/log.hpp"

#include <functional>
#include <memory>

namespace strix {

using OpenBrowser = std::function<void(std::shared_ptr<InputLog>)>;
void play(World& world, const ShowInstance& show, const OpenBrowser& browse);

} // namespace strix
