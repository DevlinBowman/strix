// Display open relationship answers and the live links touching an individual.
// The inspector reads the same graph as a question in an authored file.
#include "inspection/reports/inspect.hpp"

#include <ostream>

namespace strix {

static void endpoint(std::ostream& out, const Scalar& point) {
    if (const auto* id = std::get_if<InstanceId>(&point)) out << '@' << id->name;
    else printScalar(out, point);
}

void printFacts(std::ostream& out, const Facts& facts) {
    for (const auto& row : facts) {
        out << "        ";
        endpoint(out, row.source);
        if (row.path != "->") out << "." << row.path;
        out << " -> ";
        endpoint(out, row.target);
        out << '\n';
    }
}

bool showRelationships(std::ostream& out, const World& world, const InstanceId& id) {
    const auto connected = inspection::connections(world, id, inspection::Direction::both);
    printFacts(out, connected);
    return !connected.empty();
}

} // namespace strix
