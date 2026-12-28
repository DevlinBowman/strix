// Render the current subject and its links using the display selected by the host.
#include "inspection/reports/report.hpp"
#include "inspection/reports/inspect.hpp"

#include <ostream>

namespace strix {

static void issues(std::ostream& out, const Relationships& result) {
    for (const auto& [name, error] : result.issues) out << "    # " << name << "    " << describe(error.diagnostic) << '\n';
}

void showRelations(std::ostream& out, const World& world, const InstanceId& id) {
    const auto result = world.relationships(id);
    const bool zones = showZones(out, world, id);
    for (const auto& edge : result.edges) {
        out << "@" << edge.source << " " << edge.relation << " -> @" << edge.target.name << '\n';
    }
    const auto connected = showRelationships(out, world, id);
    if (!zones && !connected && result.edges.empty() && result.issues.empty()) out << "(none)\n";
    issues(out, result);
}

void showSubject(std::ostream& out, const World& world, const ShowInstance& show,
                 const InstanceId& id) {
    if (show) show(out, id);
    else inspect(out, world, id);

    showZones(out, world, id);
}

// Keep derived properties and actions out of the record written by :state.
void showLive(std::ostream& out, const World& world, const ShowInstance& show, const InstanceId& id) {
    showSubject(out, world, show, id);

    const auto result = world.relationships(id);
    const auto links = inspection::liveLinks(world.rules(), result);
    if (!links.empty()) out << '\n' << liveContext(world.rules(), links);
    issues(out, result);
}

} // namespace strix
