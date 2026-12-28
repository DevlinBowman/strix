// Give command-line and editor sessions the same project opening and display.
#pragma once

#include "inspection/reports/report.hpp"

namespace strix {

struct HostProfile {
    World (*open)(const Program&);
    void (*show)(std::ostream&, const World&, const InstanceId&);
};

HostProfile standardHost();

class Host {
    HostProfile profile;

public:
    World world;

    explicit Host(const Program& program, HostProfile selected = standardHost());
    ShowInstance display() const;
};

} // namespace strix
