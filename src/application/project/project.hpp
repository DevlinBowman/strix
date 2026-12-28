// Separate project membership from interpretation so hosts can see exactly
// which sources contribute to each scope before compiling either one.
#pragma once

#include "frontend/read.hpp"

#include <filesystem>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace strix {

inline constexpr auto projectFile = "strix.project";
inline constexpr auto workspaceFile = "strix.workspace";

struct Project {
    std::string name;
    std::vector<std::string> universe;
    std::vector<std::string> world;
    std::filesystem::path manifest;

    // A directory project has one manifest. Workspace groups share a manifest
    // and are distinguished by their first World source, or their first
    // Universe file for a standalone set of contracts.
    std::string key() const;
};

// Editors can supply manifest text and files that have not reached disk yet.
struct ProjectInput {
    std::function<Document(const std::filesystem::path&)> read;
    std::set<std::filesystem::path> additions;

    bool contains(const std::filesystem::path& file) const;
    Document load(const std::filesystem::path& file) const;
};

Project readProject(const std::filesystem::path& path, const ProjectInput& input = {});
std::vector<Project> workspaceProjects(const std::filesystem::path& file, const ProjectInput& input = {});

} // namespace strix
