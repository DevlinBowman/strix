// A project selects its universe once. Directory layout determines which
// declarations travel together, while authored names retain their meaning.
#include "application/project/membership.hpp"
#include "language/values.hpp"

#include <algorithm>

namespace strix {
namespace fs = std::filesystem;

static std::vector<std::string> sources(const fs::path& root, const ProjectInput& input,
                                        const fs::path& excluded = {}) {
    std::vector<std::string> files;
    // New buffers participate only in directories admitted by the same walk.
    const auto includeNew = [&](const fs::path& directory) {
        for (const auto& path : input.additions) {
            if (path.parent_path() != directory || path.extension() != ".strix") continue;
            if (path.filename().string().front() == '.' || path == excluded || fs::exists(path)) continue;
            files.push_back(path.string());
        }
    };

    includeNew(root);
    for (fs::recursive_directory_iterator it(root), end; it != end; ++it) {
        const auto& path = it->path();
        if (it->is_symlink() || path.filename().string().front() == '.' || path == excluded) {
            it.disable_recursion_pending();
            continue;
        }

        if (it->is_directory()) {
            if (input.contains(path / projectFile)) it.disable_recursion_pending();
            else includeNew(path);
            continue;
        }

        if (path.extension() == ".strix" && it->is_regular_file()) {
            files.push_back(path.string());
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

static fs::path universePath(const fs::path& root, const Declaration& project, const ProjectInput& input) {
    if (project.bindings.empty()) return {};

    const auto& field = project.bindings.front();
    if (field.key != "Universe") field.at.fail("unknown project field " + field.key);
    if (project.bindings.size() > 1) project.bindings[1].at.fail("expected only one Universe binding");

    const auto value = scalar(Catalog{}, "String", field.value, field.at);
    const auto& name = std::get<std::string>(value);
    if (name.empty()) field.at.fail("expected a universe file or directory");

    const auto path = fs::weakly_canonical(root / name);
    if (path.extension() == ".strix" && input.contains(path)) return path;
    if (!fs::exists(path)) field.at.fail("cannot find universe " + name);
    if (!fs::is_directory(path)) field.at.fail("expected a .strix file or directory");

    const auto directory = fs::canonical(path);
    const auto relative = root.lexically_relative(directory);
    if (!relative.empty() && *relative.begin() != "..") {
        field.at.fail("the universe directory cannot contain the project root");
    }
    return directory;
}

Project manifestProject(const fs::path& file, const ProjectInput& input) {
    const auto source = input.load(file);
    if (source.empty()) Source{file.string()}.fail("expected :: Name ^Project");
    if (source.size() > 1) source[1].at.fail("expected one project declaration");

    const auto& declaration = source.front();
    if (declaration.instance || declaration.parent != "Project") {
        declaration.at.fail("expected :: Name ^Project");
    }

    const auto root = file.parent_path();
    const auto universe = universePath(root, declaration, input);
    Project project{declaration.name, {}, {}, file};
    if (!universe.empty()) {
        if (fs::is_directory(universe)) {
            project.universe = sources(universe, input);
            if (project.universe.empty()) declaration.bindings.front().at.fail("no universe sources found");
        } else {
            project.universe.push_back(universe.string());
        }
    }

    project.world = sources(root, input, universe);
    return project;
}

} // namespace strix
