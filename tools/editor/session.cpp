// Keep a private World and input history per discovered project. Reopen each
// when its source snapshot changes, including edits still in memory.
#include "compiler/compile.hpp"
#include "session.hpp"
#include "index.hpp"
#include "application/host.hpp"
#include "application/completion/options.hpp"
#include "inspection/description/description.hpp"
#include "language/universe/universe.hpp"

#include <algorithm>
#include <iostream>
#include <map>
#include <sstream>

namespace strix::editor {

// A source reading needs the linker but must not open a match, run opening
// requests or replace the state and history of an existing prompt.
static std::string describe(const std::string& request, const Project& paths,
                            const Document& supplied, const Document& world) {
    std::istringstream input(request);
    Source first;
    std::size_t last;
    if (!(input >> first.line >> last) || input.get() != '\n' || !std::getline(input, first.file, '\0')) {
        throw std::runtime_error("Expected a line range and a Strix source path.");
    }

    const auto universe = std::make_shared<strata::Universe>(supplied);
    const bool external = std::find(paths.universe.begin(), paths.universe.end(), first.file) != paths.universe.end();
    const auto program = compile(world, universe);
    const auto& functions = external ? universe->module().functions : program.rules->functions;
    const auto text = inspection::describeSource(*program.rules, external ? supplied : world, functions, first, last);
    return text.empty() ? "No Strix declarations or statements in this range." : text;
}

struct Session {
    std::optional<Host> host;
    InputLog log;
    Project selected;
    Lines previous;

    bool matches(const Project& paths, const Lines& lines) const {
        return selected.manifest == paths.manifest && selected.name == paths.name
            && selected.world == paths.world && selected.universe == paths.universe
            && previous == lines;
    }

    std::string request(Sources& source, const Project& paths,
                        const std::string& mode, const std::string& line, ProfileFor profile) {
        // Discovery read the entire manifest. Only this group's ordered
        // membership and the contents of its own files affect the live World.
        source.lines.clear();
        auto supplied = source.load(paths.universe);
        auto world = source.load(paths.world);
        if (mode == "describe") return describe(line, paths, supplied, world);

        const bool reset = mode == "submit" && line == ":reset";
        if (reset || !host || !matches(paths, source.lines)) {
            auto universe = std::make_shared<strata::Universe>(std::move(supplied));
            const auto program = compile(std::move(world), std::move(universe));
            host.emplace(program, profile ? profile(paths) : standardHost());
            selected = paths;
            previous = std::move(source.lines);
            log = {};
        }

        return mode == "complete" ? complete(line) : submit(line);
    }

    std::string complete(const std::string& line) {
        auto menu = completion::suggest(host->world, log, line);
        if (line.find_first_of(" \t") == std::string::npos) {
            menu.add(":reset");
            menu.add("quit");
        }

        std::string result;
        for (const auto& item : menu.items) result += item.word + "\n";
        return result;
    }

    std::string submit(const std::string& line) {
        if (line == ":reset") return "Reopened the project.";
        if (line == ":browse") return "Use the Strix terminal for interactive browsing.";

        try {
            const auto report = log.submit(host->world, host->display(), line);
            return report.text.empty() ? "(none)" : report.text;
        } catch (const Refusal& error) {
            return trace(error).text;
        }
    }
};

// A fixed argument preserves the single-project protocol. Otherwise each frame
// supplies its own path and the reply identifies the resolved project.
int serve(const std::filesystem::path& fixed, ProfileFor profile) {
    std::map<std::string, Session> sessions;
    std::string mode, line, file = fixed.string();
    while (std::getline(std::cin, mode, '\0')) {
        if (fixed.empty() && !std::getline(std::cin, file, '\0')) break;
        if (!std::getline(std::cin, line, '\0')) break;

        Sources source;
        source.reportFiles = false;
        source.readEdits();
        if (!std::cin) break;

        std::string key = file;
        std::string reply;
        try {
            const auto paths = readProject(file, source.input());
            key = paths.key();
            if (mode == "close") sessions.erase(key);
            else reply = sessions[key].request(source, paths, mode, line, profile);
        } catch (const std::exception& error) {
            if (mode != "complete") reply = strix::report(error);
        }

        if (fixed.empty()) std::cout << key << '\0';
        std::cout << reply << '\0' << std::flush;
    }
    return 0;
}

} // namespace strix::editor
