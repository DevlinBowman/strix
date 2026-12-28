// Keep prompt usage, examples and host-specific commands in one place.
#include "application/help/help.hpp"

#include <iomanip>
#include <sstream>

namespace strix::help {

const std::vector<Command>& catalog() {
    static const std::vector<Command> commands = {
        {":help", "[topic]", "Browse commands, the manual and the current World.",
         ":help search binding", "Use :help manual for the contents or :help :context for a command."},
        {":context", "<address> [subject]", "Trace a value, declaration or rule check to its sources.",
         ":context North.Life", "Use :context Heal North to check eligibility. Retrieve the captured report with :log."},
        {":describe", "<name or expression>", "Read a declaration, field or expression in plain English.",
         ":describe Owner", "A name looks up its declaration in this World. Use :describe + for meanings by scope. Describing a request leaves it unexecuted."},
        {":relations", "<id>", "Show an individual's connections, memberships and actions.",
         ":relations North", "Use :context North.Life to follow one specific field back to its declaration."},
        {":preview", "<operation>", "Inspect a proposed change without applying it.",
         ":preview Hit North", "Supply the action, its target and any arguments. Enter the action alone to apply it."},
        {":state", "", "Print the current instance records.",
         ":state", "A * marks a field that differs from its opening value. Derived outcomes are calculated again."},
        {":issues", "", "List unresolved references and missing requirements.",
         ":issues", "Use :context with a reported name to see what its users require."},
        {":log", "[number]", "List recent inputs or retrieve a recorded answer.",
         ":log 1", "Use :log to find the entry number. Reading a record never repeats its action."},
        {":load", "<file>", "Add a source file to this session.",
         ":load more.strix", "This can introduce new rules and individuals. Check :issues after loading."},
        {":new", "<definition>", "Create one individual with the available defaults.",
         ":new Token", "The definition must supply every required value. This changes the World."},
        {":browse", "", "Open the interactive inspector. Terminal only.",
         ":browse", "Press ? for navigation help. Press q from the list to return to the same session.", Host::terminal},
        {":reset", "", "Reopen the project. Editor only.",
         ":sx :reset", "Discards the current run and its input log. The project files stay unchanged.", Host::editor},
        {"quit", "", "End this session.",
         "quit", "In the inspector, q returns to the prompt. In Neovim, use :sx quit.", Host::terminal}
    };
    return commands;
}

std::string listing(bool usage) {
    std::ostringstream out;
    out << "Strix commands\n";
    for (const auto& item : catalog()) {
        auto label = item.name;
        if (usage && !item.arguments.empty()) label += " " + item.arguments;
        out << "  " << std::left << std::setw(usage ? 40 : 12) << label << item.summary << '\n';
    }
    return out.str();
}

} // namespace strix::help
