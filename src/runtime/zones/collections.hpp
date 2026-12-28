// A zone holds one ordered list, either shared by type or scoped to its owner.
// Forward and reverse lookups use that same list.
#pragma once

#include "language/catalog.hpp"

#include <functional>

namespace strix {

struct Zone {
    InstanceId id;
    std::optional<InstanceId> owner;
    std::string name;
    std::vector<InstanceId> members;

    std::string address() const {
        return owner ? owner->name + "." + name : name;
    }
};

class World;
struct Movement;

struct Assignment {
    InstanceId subject;
    std::string field;
    Scalar value;
    Scalar before = {};
};

using TransferEffect = std::function<std::vector<Assignment>(
    const World&, const Movement&, const std::vector<Scalar>&)>;

struct Transfer {
    enum class Pick { first, chosen };

    std::string from;
    std::string to;
    Pick pick;
    std::optional<InstanceId> recipient = {};
    std::string choice = {};
    TransferEffect effect = {};
    std::function<bool(const World&, const InstanceId&, const InstanceId&)> allows = {};
    // Without a literal vocabulary, the choice names a live selector in this World.
    std::function<std::vector<Atom>(const World&)> choices = {};
    std::string eligible = {};
};

struct Movement {
    InstanceId member;
    Zone source;
    Zone destination;
    std::vector<Assignment> writes = {};
    std::string location;

    bool withinZone() const { return source.id == destination.id; }
};

enum class Execution { preview, apply };

class Zones {
public:
    const Zone* find(const InstanceId& owner, const std::string& name) const;
    const Zone* shared(const std::string& name) const;
    const Zone* forActor(const InstanceId& actor, const std::string& name) const;
    const Zone* containing(const InstanceId& member) const;
    const auto& all() const { return collections; }

    void open(Zone zone);
    Movement propose(const InstanceId& owner, const Transfer& route,
                     const std::optional<InstanceId>& choice) const;

private:
    friend class World;
    void commit(const Movement& movement);
    std::map<InstanceId, Zone> collections;

    const Zone& require(const InstanceId& owner, const std::string& name) const;
};

} // namespace strix
