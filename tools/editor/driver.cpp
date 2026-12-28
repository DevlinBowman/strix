// Select the same sources for static analysis and explicit inspection.
// Only a requested prompt session opens a live World.
#include "compiler/compile.hpp"
#include "compiler/declarations/collect.hpp"
#include "session.hpp"
#include "frontend/relations/syntax.hpp"
#include "language/native.hpp"
#include "index.hpp"
#include "language/universe/universe.hpp"

#include <iostream>
#include <set>
#include <sstream>

namespace strix::editor {
namespace fs = std::filesystem;

static void checkOpening(const Sources& source, const Program& program) {
    const auto& rules = *program.rules;
    std::set<std::string> ids;
    for (const auto& item : program.opening) {
        if (item.name != "_" && !ids.insert(item.name).second) {
            diagnostic(source.key(item.at, item.name), "duplicate instance " + item.name);
        }
        if (!rules.symbols.problem(subject(item)).empty()) continue;

        try {
            rules.catalog.realize(item);
        } catch (const std::runtime_error& e) {
            source.error(e, item.at);
        }
    }
}

static void analyze(Sources& source, const fs::path& file) {
    if (file.filename() == workspaceFile) {
        workspaceProjects(file, source.input());
        return;
    }

    const auto paths = readProject(file, source.input());
    std::cout << "project" << '\0' << paths.key() << '\0';
    Index local{source};
    local.builtins(false);
    for (const auto& path : paths.universe) std::cout << "universe" << '\0' << path << '\0';

    auto supplied = source.load(paths.universe);
    const auto universe = std::make_shared<strata::Universe>(supplied);
    const auto& module = universe->module();

    // Index exactly the defaults that survived explicit universe overrides.
    if (!source.lines.count(native::path)) {
        std::istringstream defaults(native::source);
        std::string line;
        while (std::getline(defaults, line)) source.lines[native::path].push_back(line);

        for (const auto& [name, item] : module.definitions) {
            if (item.at.file == native::path) supplied.push_back(item);
        }
    }

    Index external{source};
    external.builtins(true);
    external.declare(supplied);
    external.describe(supplied, universe.get());
    external.bindings(supplied);
    external.expressions(module.functions);
    external.issues(module.symbols);
    for (const auto& [name, role] : universe->roles()) {
        local.names.emplace(name, external.names.at(name));
    }

    auto world = source.load(paths.world);
    mergeRelationships(world);
    local.declare(world);

    Program program;
    try {
        program = compile(world, universe);
    } catch (const std::runtime_error&) {
        local.bindings(world, universe.get());
        throw;
    }

    const auto& rules = *program.rules;
    local.rules = &rules;
    local.outputs();
    local.describe(world);
    local.bindings(world, universe.get());
    local.expressions(rules.functions);
    local.expressions(rules.clauses);
    local.issues(rules.symbols);
    checkOpening(source, program);
    std::cout << "linked" << '\0';
}

int run(int argc, char** argv, ProfileFor profile) {
    if ((argc == 2 || argc == 3) && std::string(argv[1]) == "--session") {
        return serve(argc == 3 ? argv[2] : "", profile);
    }
    if (argc != 2) return 1;

    Sources source;
    source.readEdits();

    try {
        locateDefinitions(argv[0]);
        analyze(source, std::filesystem::weakly_canonical(std::filesystem::absolute(argv[1])));
    } catch (const std::exception& e) {
        source.error(e, {argv[1], 1});
    }
    return 0;
}

} // namespace strix::editor
