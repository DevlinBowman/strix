// Prove that a new generation can build and use itself in a process
// that has the graph loader and execution engine but no native linker.
#include "../tool/image.hpp"

#include "application/project/project.hpp"

#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("expected the compiler project");
        const std::string root = argv[1];
        const auto sources = bootstrap::readSources(strix::readProject(root).world);
        const auto next = bootstrap::buildFromImage(bootstrap::compilerGraph(), sources, true);

        const auto files = bootstrap::readSources({root + "/checks/inference.strix"});
        const auto answer = bootstrap::run(next, files, "AdjustReading 20");
        if (!(answer == strix::Value{strix::Scalar{42}})) throw std::runtime_error("wrong rebuilt result");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << strix::report(error) << '\n';
        return 1;
    }
}
