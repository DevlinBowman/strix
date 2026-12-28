// Read one line at a time and share the current session with the terminal browser.
#include "repl/prompt.hpp"
#include "terminal/output.hpp"
#include "inspection/catalog.hpp"

#include <iostream>
#include <sstream>

namespace strix {

void play(World& world, const ShowInstance& show, const OpenBrowser& browse) {
    const auto unresolved = inspection::index(world, inspection::Section::issues).size();
    std::cout << "Strix | :help for commands";
    if (unresolved) std::cout << " | :issues (" << unresolved << ")";
    std::cout << " | quit to exit\n";

    auto log = std::make_shared<InputLog>();
    std::string line;
    while (std::cout << "> " && std::getline(std::cin, line)) {
        try {
            std::istringstream input(line);
            std::string verb, extra;
            if (!(input >> verb)) continue;
            if (verb == "quit" && !(input >> extra)) break;

            if (verb == ":browse" && !(input >> extra)) browse(log);
            else printReport(log->submit(world, show, line));
        } catch (const Refusal& error) {
            printReport(trace(error));
        } catch (const std::runtime_error& error) {
            std::cout << strix::report(error) << '\n';
        }
    }
}

} // namespace strix
