// Share command names, usage and availability across completion and help.
// An unloaded CLI can consult the same guides as a live session.
#pragma once

#include <string>
#include <vector>

namespace strix {
class World;

namespace help {

enum class Host { shared, terminal, editor };

struct Command {
    std::string name;
    std::string arguments;
    std::string summary;
    std::string example;
    std::string detail;
    Host host = Host::shared;
};

const std::vector<Command>& catalog();
std::string listing(bool usage);
std::string lookup(const std::string& topic, const World* world = nullptr);
std::string worldTopic(const World& world, const std::string& topic);
const std::vector<std::string>& sections();

} // namespace help
} // namespace strix
