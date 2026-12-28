// Translate command-line input into a project selection or explicit list of sources.
#pragma once

#include "application/project/project.hpp"
#include "language/program.hpp"

#include <filesystem>
#include <iosfwd>

namespace strix {

bool browsing(int argc, char** argv);
void showProject(std::ostream& out, const std::filesystem::path& path);
Program loadProject(const Project& project);
Program loadGame(int argc, char** argv);

} // namespace strix
