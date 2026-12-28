// Select the project opening and display together for every interactive client.
#include "application/host.hpp"
#include "inspection/reports/inspect.hpp"

namespace strix {

HostProfile standardHost() {
    return {
        [](const Program& program) { return World(program); },
        inspect
    };
}

Host::Host(const Program& program, HostProfile selected)
    : profile(selected), world(profile.open(program)) {}

ShowInstance Host::display() const {
    return [this](std::ostream& out, const InstanceId& id) {
        profile.show(out, world, id);
    };
}

} // namespace strix
