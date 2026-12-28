// Provide read-only navigation over the current Strix World. A link identifies
// its destination by scope and name, independently of how a host displays it.
#pragma once

#include "runtime/world.hpp"

namespace strix::inspection {

enum class Section { world, universe, instances, actions, issues, collections, inputs };
enum class Kind { symbol, supplied, opening, instance, input };

struct Target {
    Kind kind;
    std::string name;

    bool operator==(const Target& other) const {
        return kind == other.kind && name == other.name;
    }
};

struct Check {
    std::string rule;
    InstanceId subject;
};

struct ZoneCommand {
    std::string input;
    std::string choice;
    std::optional<InstanceId> sharedDestination = {};

    std::string label() const {
        return choice.empty() ? input : input + " <" + choice + ">";
    }
};

struct Link {
    Target target;
    std::string token = {};
    std::optional<Check> check = {};
    int depth = 0;
    std::optional<ZoneCommand> operation = {};
};

using Links = std::vector<Link>;

std::string status(const Symbol& entry);
const Declarations& definitions(const Rulebook& rules, Kind kind);
const Declaration* declaration(const World& world, const Target& target);
std::vector<std::string> declarationLineage(const Rulebook& rules, const std::string& model);
Links index(const World& world, Section section);
std::vector<Operation> assignedOperations(const World& world);
Links outline(const World& world, Section section);
std::string stateBinding(const Rulebook& rules, const std::string& outcome);
Links liveLinks(const Rulebook& rules, const Relationships& result);
enum class Direction { incoming, both };
Facts connections(const World& world, const InstanceId& id, Direction direction);
Links zoneCommands(const World& world, const Zone& zone, const InstanceId& member,
                   const Transfer* filter = nullptr);
Links applicable(const World& world, const Target& target);
Links related(const World& world, const Target& target);

} // namespace strix::inspection
