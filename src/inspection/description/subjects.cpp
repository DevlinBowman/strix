// Read the authored source behind a standalone name. Follow stored identities
// and field contracts without running a calculation or sampling a selection.
#include "inspection/description/reading.hpp"
#include "inspection/catalog.hpp"
#include "language/universe/universe.hpp"

namespace strix::inspection::reading {

std::string opening(const World& world, const std::string& name) {
    const auto* item = world.openingRequest({name});
    if (!item) {
        const auto live = world.instances().find({name});
        if (live == world.instances().end()) throw std::runtime_error("unknown instance " + name);
        return say("LiveInstance", {name, live->second.definition}) + "\n";
    }

    Writer writer{world.rules()};
    writer.declaration(*item, world.rules().functions);
    return writer.text;
}

namespace {

std::string declared(const World& world, const std::string& name) {
    const auto& rules = world.rules();
    Writer writer{rules};
    if (const auto* item = nativeDeclaration(name)) {
        writer.declaration(*item, rules.functions);
    } else if (const auto* item = declaration(world, {inspection::Kind::symbol, name})) {
        writer.declaration(*item, rules.functions);
    } else if (const auto* item = declaration(world, {inspection::Kind::supplied, name})) {
        writer.declaration(*item, rules.universe->module().functions);
    }
    return writer.text;
}

std::string member(const World& world, const std::string& model, const std::string& key) {
    const auto& rules = world.rules();
    const auto lineage = declarationLineage(rules, model);
    Writer writer{rules};
    for (auto it = lineage.rbegin(); it != lineage.rend(); ++it) {
        const auto* item = declaration(world, {inspection::Kind::symbol, *it});
        if (!item) continue;

        for (const auto& field : item->bindings) {
            if (field.key != key && field.key != "; " + key) continue;
            if (rules.catalog.instantiable(*it)) {
                writer.line(0, *it + "." + key);
                writer.data(field, false);
            } else {
                writer.only = &field;
                writer.declaration(*item, rules.functions);
                return writer.text;
            }
        }
    }
    if (!writer.text.empty()) return writer.text;

    const auto contract = rules.catalog.read(model, key);
    if (contract.derived) return declared(world, key);
    if (contract.provided) return say("ProvidedField", {key, contract.type}) + "\n";
    return {};
}

std::string binding(const World& world, Address& path) {
    const auto& subject = world.bindings().at(path.root);
    const auto* value = std::get_if<Value>(&subject.root);
    const auto* scalar = value ? std::get_if<Scalar>(value) : nullptr;
    if (scalar) {
        path.fields.insert(path.fields.begin(), subject.fields.begin(), subject.fields.end());
        if (const auto* id = std::get_if<InstanceId>(scalar)) {
            path.kind = Address::Kind::instance;
            path.root = id->name;
            return {};
        }
        if (const auto* ref = std::get_if<Reference>(scalar)) {
            path.kind = Address::Kind::definition;
            path.root = ref->name;
            return {};
        }
        if (const auto* held = std::get_if<Application>(scalar)) {
            return say("ReadExpression", {say("SpecifiedAction", {spelling(*held)})}) + "\n";
        }
    }
    return say(value ? "StoredBinding" : "LiveBinding", {path.root, path.root}) + "\n";
}

} // namespace

std::string named(const World& world, const std::string& name, bool addressed) {
    const auto& rules = world.rules();
    const auto source = declared(world, name);
    if (!source.empty()) return source;

    auto path = world.address(name);
    if (path.kind == Address::Kind::unresolved) {
        if (rules.symbols.find(name)) return rules.symbols.problem(name) + "\n";
        return alternatives(world, name, addressed);
    }
    if (path.kind == Address::Kind::local) {
        const auto text = binding(world, path);
        if (!text.empty()) return text;
    }

    auto model = path.root;
    if (path.kind == Address::Kind::instance) {
        if (path.fields.empty()) return opening(world, path.root);
        const auto* item = world.openingRequest({path.root});
        model = item ? item->parent : world.instance({path.root}).definition;

        if (!addressed && path.fields.size() == 1) {
            for (const auto& op : assignedOperations(world)) {
                if (op.actor.name != path.root || op.slot != path.fields.front()) continue;
                return say("AssignedCall", {name, "@" + op.name, op.address()}) + "\n" + declared(world, op.name);
            }
        }
    }
    if (path.fields.empty()) {
        const auto text = declared(world, model);
        if (!text.empty()) return text;
    }

    for (std::size_t i = 0; i < path.fields.size(); ++i) {
        const auto& key = path.fields[i];
        if (key == "^") break;
        if (i + 1 == path.fields.size()) {
            const auto text = member(world, model, key);
            if (!text.empty()) return text;
        }
        const auto contract = rules.catalog.read(model, key);
        if (contract.evidence == Evidence::missing) return alternatives(world, name, addressed, model);
        if (contract.type.empty()) break;
        model = contract.type;
    }

    const auto expression = addressed ? "@" + name : name;
    return say("ReadExpression", {expressionText(world, expression)}) + "\n";
}

} // namespace strix::inspection::reading
