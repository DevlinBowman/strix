// Follow the resolved holder through its actual ancestry. Keep uses of a
// field distinct from requirements introduced by the rule under inspection.
#include "inspection/context.hpp"
#include "language/universe/universe.hpp"

#include <utility>

namespace strix::inspection {
namespace {

Location resolve(const World& world, const std::string& path, Resolution& evidence) {
    const auto address = world.address(path);
    const auto& symbols = world.rules().symbols;
    if (address.kind == Address::Kind::unresolved) {
        if (symbols.find(path) || world.rules().universe->module().symbols.find(path)) {
            return {Reference{path}};
        }

        // Discovery can know the requirements on a model before the author defines it.
        const auto dot = path.rfind('.');
        if (dot != std::string::npos && symbols.find(path.substr(0, dot))) {
            return {Reference{path.substr(0, dot)}, path.substr(dot + 1)};
        }
        throw runtimeFailure("Undefined", "unknown subject " + path, path);
    }

    if (address.fields.size() == 1) {
        const auto& root = address.root;
        const auto* symbol = symbols.find(root);
        if (address.kind == Address::Kind::definition && symbol && !symbol->ready()) {
            return {Reference{root}, address.fields.front()};
        }
        if (address.kind == Address::Kind::instance && world.pending().count({root})) {
            return {InstanceId{root}, address.fields.front()};
        }
    }
    return world.resolve(path, &evidence);
}

// Discovery names a nested conditional by its clause. Keep the enclosing
// function so all inputs and alternatives remain in scope at that site.
const Source* clause(const std::vector<Binding>& block, const std::string& key) {
    for (const auto& field : block) {
        if (field.key == key) return &field.at;
        if (const auto* at = clause(field.entries, key)) return at;
    }
    return nullptr;
}

std::optional<Declaration> excerpt(const Declaration* item, const std::string& key,
                                   const std::string& scope = {}) {
    if (!item) return {};
    if (key.empty()) return *item;

    auto selected = *item;
    selected.bindings.clear();
    selected.annotations.clear();
    bool found = false;
    for (const auto& field : item->bindings) {
        if (field.key == key || field.key == "; " + key) {
            if (!found) selected.at = field.at;
            found = true;
            selected.bindings.push_back(field);
        } else if (!scope.empty() && field.key == scope) {
            selected.bindings.push_back(field);
        }
    }
    if (!found && !item->result.empty()) {
        const auto* at = clause(item->bindings, key);
        if (!at) return {};

        selected = *item;
        selected.at = *at;
        return selected;
    }
    if (!found) return {};
    if (!item->question.empty()) return *item;
    return selected;
}

void requirements(Context& result, const Rulebook& rules, const std::string& name) {
    for (const auto& [model, entry] : rules.symbols.all()) {
        // A selector also indexes its base model's expectations. Keep one copy.
        if (rules.hasClause(model)) continue;
        for (const auto& use : entry.expected) {
            if (use.owner != name && rules.symbols.origin(use.owner) != name) continue;
            if (!result.target.field.empty() && use.site != result.target.field) continue;

            result.requirements.push_back({model, use});
        }
    }
}

void declarations(Context& result, const World& world) {
    const auto& rules = world.rules();
    const auto& model = result.model;
    const auto& key = result.target.field;
    const auto* entry = rules.symbols.find(model);
    const bool data = !result.supplied && rules.catalog.instantiable(model);
    if (result.supplied) result.lineage = {model};
    else result.lineage = declarationLineage(rules, model);

    const auto kind = result.supplied ? Kind::supplied : Kind::symbol;
    for (auto it = result.lineage.rbegin(); it != result.lineage.rend(); ++it) {
        const auto* item = declaration(world, {kind, *it});
        const auto role = item ? rules.roles().find(item->parent) : rules.roles().end();
        const auto scope = role == rules.roles().end() ? "" : role->second.subject;
        auto selected = excerpt(item, key, scope);
        if (selected) result.sources.push_back(std::move(*selected));

        const auto* symbol = rules.symbols.find(*it);
        if (result.supplied || !symbol || key.empty()) continue;
        for (const auto& use : symbol->expected) {
            if (use.field == key) result.consumers.push_back({*it, use});
        }
    }

    if (result.supplied) return;
    if (data) {
        if (key.empty()) {
            result.derived = rules.derivedFields(model);
        } else {
            const auto contract = rules.catalog.read(model, key);
            result.provided = contract.provided;
            if (contract.derived) result.derived.push_back(key);
        }
    } else if (entry) {
        requirements(result, rules, model);
    }
}

} // namespace

Context context(const World& world, const std::string& path) {
    Resolution evidence;
    auto location = resolve(world, path, evidence);
    Context result{std::move(location), std::move(evidence)};
    const auto& target = result.target;
    const auto& rules = world.rules();
    const auto* value = target.value ? std::get_if<Scalar>(&*target.value) : nullptr;
    if (!target.value && target.field.empty() && !std::holds_alternative<InstanceId>(target.owner)) {
        value = &target.owner;
    }
    if (value) {
        const auto lookup = [&](const InstanceId& id) -> const Instance& { return world.instance(id); };
        const Evaluation view{rules.functions, rules.catalog, rules.symbols, lookup};
        result.valueType = view.typeOf(*value, {"<input>"});
    }

    if (const auto* id = std::get_if<InstanceId>(&target.owner)) {
        const auto* request = world.openingRequest(*id);
        result.opening = excerpt(request, target.field);
        result.pending = world.pending().count(*id);
        if (result.pending) {
            result.model = request->parent;
        } else {
            const auto& record = world.instance(*id);
            result.model = record.definition;
            if (record.changed(target.field)) result.original = record.originals.at(target.field);
            if (target.field.empty()) {
                try {
                    result.incoming = connections(world, *id, Direction::incoming);
                } catch (const Failure& error) {
                    result.connectionIssue = error.diagnostic;
                }
            }
        }
    } else if (const auto* ref = std::get_if<Reference>(&target.owner)) {
        result.model = ref->name;
        const auto* entry = rules.symbols.find(result.model);
        result.supplied = ref->layer == Layer::universe || (entry && entry->supplied) ||
                          (!entry && rules.universe->module().symbols.find(result.model));
    } else {
        return result;
    }

    declarations(result, world);
    if (!target.field.empty() && !target.value && result.sources.empty() && !result.opening &&
        result.consumers.empty() && result.derived.empty() && !result.provided) {
        throw MissingSubject("missing field at @" + path, path);
    }
    return result;
}

} // namespace strix::inspection
