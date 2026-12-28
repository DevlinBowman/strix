// Read explicit groups relative to the workspace. A shared Universe can serve
// many Worlds but a World source must identify a single group.
#include "application/project/project.hpp"
#include "language/values.hpp"

namespace strix {
namespace fs = std::filesystem;

std::vector<Project> workspaceProjects(const fs::path& file, const ProjectInput& input) {
    std::vector<Project> groups;
    std::set<fs::path> members;
    for (const auto& item : input.load(file)) {
        if (item.instance || item.parent != "Project") item.at.fail("expected :: Name ^Project");

        Project group{item.name, {}, {}, file};
        for (const auto& entry : item.bindings) {
            const auto text = scalar(Catalog{}, "String", entry.value, entry.at);
            const auto path = fs::weakly_canonical(file.parent_path() / std::get<std::string>(text));
            if (path.extension() != ".strix") entry.at.fail("expected a .strix file");

            if (entry.key == "Source") {
                if (!members.insert(path).second) entry.at.fail("multiple projects for " + path.string());
                group.world.push_back(path.string());
            } else if (entry.key == "Universe") {
                group.universe.push_back(path.string());
            } else {
                entry.at.fail("unknown project field " + entry.key);
            }
        }
        groups.push_back(std::move(group));
    }

    return groups;
}

} // namespace strix
