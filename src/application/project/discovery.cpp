// Resolve the same source, directory or manifest for every host. A directory
// project takes precedence over workspace groups for otherwise standalone files.
#include "application/project/membership.hpp"

#include <algorithm>
#include <stdexcept>

namespace strix {
namespace fs = std::filesystem;

bool ProjectInput::contains(const fs::path& file) const {
    return additions.count(file) || fs::is_regular_file(file);
}

Document ProjectInput::load(const fs::path& file) const {
    if (read) return read(file);
    return readFiles({file.string()});
}

// A rules-only group has no World source. Its Universe files identify
// the group just as World files identify an ordinary project.
static const std::vector<std::string>& entries(const Project& project) {
    return project.world.empty() ? project.universe : project.world;
}

std::string Project::key() const {
    if (manifest.filename() == projectFile) return manifest.string();
    return entries(*this).at(0);
}

static bool includes(const std::vector<std::string>& files, const fs::path& path) {
    return std::find(files.begin(), files.end(), path.string()) != files.end();
}

static bool inside(const fs::path& file, const fs::path& directory) {
    const auto relative = file.lexically_relative(directory);
    return !relative.empty() && *relative.begin() != "..";
}

static Project fromWorkspace(const fs::path& workspace, const fs::path& path, const ProjectInput& input) {
    const bool directory = fs::is_directory(path) || path == workspace;
    Project selected;
    bool supplied = false;
    for (auto& group : workspaceProjects(workspace, input)) {
        if (directory) {
            const auto& files = entries(group);
            const auto member = [&](const fs::path& file) { return path == workspace || inside(file, path); };
            if (std::none_of(files.begin(), files.end(), member)) continue;
        } else {
            if (includes(group.world, path)) return group;
            if (!includes(group.universe, path)) continue;

            // A shared Universe alone cannot select one of its consumer Worlds.
            supplied = true;
            if (!group.world.empty()) continue;
        }

        if (!selected.manifest.empty()) {
            throw std::runtime_error("multiple projects in " + workspace.string() + ", choose a Source file");
        }

        selected = std::move(group);
    }

    if (!selected.manifest.empty()) return selected;
    if (directory) {
        throw std::runtime_error("no matching project in " + workspace.string() + ", choose a Source file");
    }
    if (supplied) return {{}, {path.string()}, {}, workspace};
    return {{}, {}, {path.string()}, {}};
}

Project readProject(const fs::path& path, const ProjectInput& input) {
    const auto entry = fs::weakly_canonical(fs::absolute(path));
    const bool directory = fs::is_directory(entry);
    if (!directory && !input.contains(entry)) throw std::runtime_error("cannot open " + path.string());

    if (entry.filename() == projectFile) return manifestProject(entry, input);
    if (entry.filename() == workspaceFile) return fromWorkspace(entry, entry, input);

    fs::path workspace;
    auto root = directory ? entry : entry.parent_path();
    while (!root.empty()) {
        const auto manifest = root / projectFile;
        if (input.contains(manifest)) {
            auto project = manifestProject(manifest, input);
            if (directory || includes(project.world, entry) || includes(project.universe, entry)) return project;
            break;
        }

        if (workspace.empty() && input.contains(root / workspaceFile)) workspace = root / workspaceFile;
        if (root == root.root_path()) break;
        root = root.parent_path();
    }

    if (!workspace.empty()) return fromWorkspace(workspace, entry, input);
    if (directory) throw std::runtime_error("no strix.project or strix.workspace found above " + entry.string());
    return {{}, {}, {entry.string()}, {}};
}

} // namespace strix
