// Keep scalar identities shared by live values and diagnostic evidence without importing a catalog.
#pragma once

#include "frontend/read.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <variant>

namespace strix {

using Number = std::int32_t;

struct Atom {
    std::string text;
    bool operator==(const Atom& other) const { return text == other.text; }
};

struct Reference {
    std::string name;
    // Selection changes how we display a name, never which declaration it denotes.
    bool selected = false;
    Layer layer = Layer::world;

    bool operator==(const Reference& other) const { return layer == other.layer && name == other.name; }
    bool operator<(const Reference& other) const {
        if (layer != other.layer) return layer < other.layer;
        return name < other.name;
    }
};

struct InstanceId {
    std::string name;
    bool operator<(const InstanceId& other) const { return name < other.name; }
    bool operator==(const InstanceId& other) const { return name == other.name; }
};

// A nested item owns an immutable sequence. Reading the item restores an ordinary ordered value.
struct Nested {
    struct Contents;
    std::shared_ptr<const Contents> data;
    bool operator==(const Nested& other) const;
};

// A specified application can be passed around like any other value. It
// carries no World, execution permission or cached answer.
struct Application {
    struct Data;
    std::shared_ptr<const Data> data;
    bool operator==(const Application& other) const;
};

// Two successful executions of the same request are different occurrences.
// Aliases keep the identity of the one execution they observed.
struct RecordedAction {
    struct Data;
    std::shared_ptr<const Data> data;
    bool operator==(const RecordedAction& other) const { return data == other.data; }
};

using Scalar = std::variant<Number, bool, std::string, Atom, Reference, InstanceId, Nested, Application, RecordedAction>;
using Ordered = std::vector<Scalar>;

struct Nested::Contents {
    Ordered items;
    std::size_t size;
    std::size_t depth;
};

inline bool Nested::operator==(const Nested& other) const {
    return data == other.data || data->items == other.data->items;
}

} // namespace strix
