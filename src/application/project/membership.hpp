// Expand a single directory manifest once discovery has identified the project boundary.
#pragma once

#include "application/project/project.hpp"

namespace strix {

Project manifestProject(const std::filesystem::path& file, const ProjectInput& input);

} // namespace strix
