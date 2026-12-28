// Present a live copy with its nested rows after its current fields.
// State snapshots use plain values so the references can be read back.
#include "inspection/reports/inspect.hpp"

#include <ostream>

namespace strix {

void inspectField(std::ostream& out, const World& world, const InstanceId& id, const std::string& key) {
    const auto& object = world.instance(id);
    const auto* value = object.find(key);
    if (!value) throw std::runtime_error("missing field " + key + " on ^" + object.definition);

    const SourceLayout layout{{}, {}, &world.rules().declarations};
    printField(out, key, *value, object.changed(key), layout, inlineRows(layout, object.definition, key, *value));
}

std::string instanceHead(const InstanceId& id, const std::string& definition) {
    return "; " + id.name + " ^" + definition;
}

void inspect(std::ostream& out, const InstanceId& id, const Instance& object,
             const SourceLayout& layout) {
    out << layout.indent << instanceHead(id, object.definition) << '\n';
    std::vector<const Binding*> nested;
    for (const auto& [key, value] : object.fields) {
        const auto link = [&](const std::string& key, const InstanceId& target) {
            if (layout.field) layout.field(key);
            out << layout.indent << (object.changed(key) ? "  * " : "    ") << key << " -> @" << target.name << '\n';
        };
        const auto* scalar = std::get_if<Scalar>(&value);
        if (scalar && std::holds_alternative<InstanceId>(*scalar)) {
            link(key, std::get<InstanceId>(*scalar));
        } else if (const auto* ids = std::get_if<InstanceList>(&value)) {
            for (const auto& target : *ids) link(key, target);
        } else if (const auto* rows = inlineRows(layout, object.definition, key, value)) {
            nested.push_back(rows);
        } else {
            printField(out, key, value, object.changed(key), layout);
        }
    }

    for (const auto* field : nested) {
        out << '\n';
        const auto& key = field->key;
        printField(out, key, object.fields.at(key), object.changed(key), layout, field);
    }
}

void inspect(std::ostream& out, const World& world, const InstanceId& id) {
    inspect(out, id, world.instance(id), {{}, {}, &world.rules().declarations});
}

void inspect(std::ostream& out, const World& world) {
    for (const auto& [id, object] : world.instances()) inspect(out, id, object);
}

} // namespace strix
