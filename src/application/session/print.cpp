// Project interpreter output onto the terminal using its standard value rendering.
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "application/session/session.hpp"

#include <sstream>

namespace strix {

Report printStatements(const World& world, const std::vector<Binding>& statements) {
    std::ostringstream out;
    for (const auto& item : session::output(world, statements)) {
        printOutput(out, item.value, item.newline);
    }
    return {out.str()};
}

} // namespace strix
