// Show the same collection through its address and each member's live location.
// The acting player's assigned transfers supply the commands.
#include "inspection/reports/inspect.hpp"
#include "inspection/reports/report.hpp"
#include "inspection/catalog.hpp"

#include <ostream>

namespace strix {

std::string zoneHead(const Zone& zone) {
    const auto address = "@" + zone.address();
    return address + " [" + std::to_string(zone.members.size()) + "] @" + zone.id.name;
}

static const char* indent(bool comment) {
    return comment ? "    # " : "    ";
}

void showZone(std::ostream& out, const Zone& zone, bool comment) {
    out << indent(comment) << zoneHead(zone) << " :";
    for (const auto& member : zone.members) out << " " << member.name;
    out << '\n';
}

static void commands(std::ostream& out, const World& world, const Zone& zone,
                     const InstanceId& member, bool comment) {
    for (const auto& link : inspection::zoneCommands(world, zone, member)) {
        out << indent(comment) << "    " << link.token << '\n';
    }
}

void showCollection(std::ostream& out, const World& world, const Zone& zone, bool comment) {
    out << indent(comment) << zoneHead(zone) << '\n';
    for (const auto& member : zone.members) {
        out << indent(comment) << instanceHead(member, world.instance(member).definition) << '\n';
        commands(out, world, zone, member, comment);
    }
}

bool showZones(std::ostream& out, const World& world, const InstanceId& subject, bool comment) {
    bool shown = false;
    for (const auto& [id, zone] : world.zones().all()) {
        if (id == subject) showCollection(out, world, zone, comment);
        else if (zone.owner == subject) showZone(out, zone, comment);
        else continue;

        shown = true;
    }

    const auto* zone = world.zones().containing(subject);
    if (!zone) return shown;

    out << indent(comment) << "@" << subject.name << " in " << zoneHead(*zone) << '\n';
    commands(out, world, *zone, subject, comment);
    return true;
}

} // namespace strix
