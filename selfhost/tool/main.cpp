// Use the embedded Strix compiler to check the next generation or run a user
// expression on the native execution engine.
#include "image.hpp"

#include "application/project/project.hpp"
#include "inspection/reports/inspect.hpp"

#include <iostream>

namespace {

void usage(std::ostream& out) {
    out << "strix-bootstrap check [file.strix ...]\n"
        << "strix-bootstrap run [file.strix ...] 'expression'\n";
}

void check(const strix::Ordered& embedded, std::vector<std::string> files) {
    const bool self = files.empty();
    if (self) files = strix::readProject(STRIX_SELFHOST_DIR).world;

    const auto sources = bootstrap::readSources(files);
    const auto compiled = bootstrap::buildFromImage(embedded, sources, self);

    const auto native = bootstrap::native(files);
    const auto slots = native.compareCode(compiled);
    if (self) std::cout << files.size() << " modules rebuilt identically, ";
    std::cout << compiled.size() << " functions and " << slots << " slots match the native compiler\n";
}

int execute(int argc, char** argv) {
    const std::string command = argc > 1 ? argv[1] : "--help";
    if (command == "--help") {
        usage(std::cout);
        return 0;
    }

    const bool verify = command == "check";
    if (!verify && (command != "run" || argc < 3)) {
        usage(std::cerr);
        return 2;
    }

    const auto embedded = bootstrap::compilerGraph();
    if (verify) {
        check(embedded, {argv + 2, argv + argc});
        return 0;
    }

    const std::vector<std::string> files(argv + 2, argv + argc - 1);
    const auto compiler = bootstrap::load(embedded);
    const auto result = bootstrap::run(compiler, bootstrap::readSources(files), argv[argc - 1]);
    strix::printOutput(std::cout, result, true);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        return execute(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << strix::report(error) << '\n';
        return 1;
    }
}
