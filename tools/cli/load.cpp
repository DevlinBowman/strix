// Both terminal hosts accept one project or explicit files. Keep the
// universe separate until its contracts are available to the world linker.
#include "compiler/compile.hpp"
#include "cli/cli.hpp"
#include "language/universe/universe.hpp"

namespace strix {
namespace fs = std::filesystem;

static bool isProject(const fs::path& path) {
    return path.filename() == projectFile || path.filename() == workspaceFile || fs::is_directory(path);
}

static UniverseSource authored(const std::vector<std::string>& files) {
    if (files.empty()) return {};

    return std::make_shared<strata::Universe>(readFiles(files));
}

bool browsing(int argc, char** argv) {
    return argc > 1 && std::string(argv[1]) == "browse";
}

static fs::path projectPath(int argc, char** argv) {
    if (argc == 1) return ".";
    if (argc == 2) {
        const std::string argument = argv[1];
        if (argument != "--no-universe" && argument != "--universe") return argument;
    }

    return {};
}

void showProject(std::ostream& out, const fs::path& path) {
    const auto project = readProject(path);
    out << "Project  " << (project.name.empty() ? "(standalone)" : project.name) << '\n';
    if (!project.manifest.empty()) {
        out << "Root     " << project.manifest.parent_path().string() << '\n'
            << "Manifest " << project.manifest.string() << '\n';
    }

    if (project.universe.empty()) out << "Universe (native)\n";
    for (const auto& file : project.universe) out << "Universe " << file << '\n';
    for (const auto& file : project.world) out << "Source   " << file << '\n';
}

Program loadProject(const Project& project) {
    return compile(readFiles(project.world), authored(project.universe));
}

Program loadGame(int argc, char** argv) {
    if (browsing(argc, argv)) {
        ++argv;
        --argc;
    }

    const auto path = projectPath(argc, argv);
    if (!path.empty()) return loadProject(readProject(path));

    UniverseSource universe;
    int first = 1;
    if (std::string(argv[1]) == "--no-universe") {
        if (argc < 3) throw std::runtime_error("expected --no-universe <source.strix> ...");
        first = 2;
    } else if (std::string(argv[1]) == "--universe") {
        if (argc < 4) throw std::runtime_error("expected --universe <rules.strix> <source.strix> ...");
        universe = authored({argv[2]});
        first = 3;
    }

    for (int index = first; index < argc; ++index) {
        if (isProject(argv[index])) {
            throw std::runtime_error("open a project on its own or pass explicit source files");
        }
    }
    return compile(readFiles({argv + first, argv + argc}), universe);
}

} // namespace strix
