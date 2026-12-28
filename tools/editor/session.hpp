// Exchange prompt requests over the editor's local input and output pipes.
#pragma once

#include "editor/driver.hpp"

namespace strix::editor {

int serve(const std::filesystem::path& file, ProfileFor profile);

} // namespace strix::editor
