// Open one host and share its live World between the prompt and the browser.
#include "application/help/help.hpp"
#include "cli/cli.hpp"
#include "cli/terminal.hpp"

#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--show-project") {
            if (argc > 3) throw std::runtime_error("expected strix --show-project [path]");
            strix::showProject(std::cout, argc == 3 ? argv[2] : ".");
            return 0;
        }

        if (argc > 1 && (std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h")) {
            std::string topic;
            for (int i = 2; i < argc; ++i) {
                if (!topic.empty()) topic += ' ';
                topic += argv[i];
            }
            if (topic.empty()) {
                std::cout << "Usage\n"
                          << "  strix [browse] [path]    Find the project for a file or directory.\n"
                          << "  strix [browse] [--universe rules.strix | --no-universe] source.strix ...\n"
                          << "  strix --show-project [path]    List the selected sources without running them.\n"
                          << "  strix --help [topic]    Read help without opening a project.\n\n";
            }
            std::cout << strix::help::lookup(topic);
            return 0;
        }

        const auto program = strix::loadGame(argc, argv);
        strix::runTerminal(program, strix::browsing(argc, argv));
    } catch (const std::exception& error) {
        std::cerr << strix::report(error) << '\n';
        return 1;
    }
}
