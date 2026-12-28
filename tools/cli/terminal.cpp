// Keep one live World as a terminal session switches between the prompt and inspector.
#include "cli/terminal.hpp"
#include "application/session/commands.hpp"
#include "inspector/terminal.hpp"
#include "repl/prompt.hpp"
#include "terminal/output.hpp"

#include <iostream>

namespace strix {

void runTerminal(const Program& program, bool browser, HostProfile profile) {
    Host host(program, profile);
    auto& world = host.world;
    const auto show = host.display();
    const auto output = printStatements(world, program.output);
    if (browser) {
        browse(world, show, {}, output);
        return;
    }

    printReport(output);
    if (!output.text.empty() && output.text.back() != '\n') std::cout << '\n';

    const auto openBrowser = [&](std::shared_ptr<InputLog> history) {
        browse(world, show, history);
    };
    play(world, show, openBrowser);
}

} // namespace strix
