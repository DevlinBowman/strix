// Resolve fields and declared ancestry through the active evaluation.
// A projection or saved decision supplies its own instance lookup.
#include "interpreter/evaluation.hpp"
#include "standard/library.hpp"

namespace strix {

std::string Evaluation::typeOf(const Scalar& value, const Source& at) const {
    if (const auto* id = std::get_if<InstanceId>(&value)) {
        if (!lookup) at.fail("no live world for ; " + id->name, "Unbound", Phase::runtime);
        return lookup(*id).definition;
    }

    if (const auto* ref = std::get_if<Reference>(&value)) return ref->name;
    if (std::holds_alternative<Number>(value)) return "Integer";
    if (std::holds_alternative<bool>(value)) return "Boolean";
    if (std::holds_alternative<std::string>(value)) return "String";
    if (std::holds_alternative<Nested>(value)) return "+";
    if (std::holds_alternative<Application>(value)) return "Application";
    if (std::holds_alternative<RecordedAction>(value)) return "Occurrence";
    return "Atom";
}

// A copied or recomposed list keeps each row's original name. Never
// infer a key from an ordinary dotted reference or silently take a tie.
std::map<std::string, std::optional<Reference>> Evaluation::namedRows(const Ordered& rows) const {
    std::map<std::string, std::optional<Reference>> names;
    for (const auto& row : rows) {
        const auto* ref = std::get_if<Reference>(&row);
        if (!ref || ref->selected) continue;

        const auto* model = definition(*ref);
        if (!model || model->rowKey.empty()) continue;

        const auto [entry, unique] = names.emplace(model->rowKey, *ref);
        if (!unique) entry->second.reset();
    }
    return names;
}

Reference Evaluation::namedRow(const Ordered& rows, const std::string& key) const {
    const auto names = namedRows(rows);
    const auto found = names.find(key);
    if (found == names.end()) throw MissingSubject("no ordered row named " + key, key);
    if (!found->second) throw runtimeFailure("InvalidAddress", "multiple rows named " + key + ", use a position", key);

    return *found->second;
}

Reference Evaluation::parent(const Scalar& owner) const {
    if (const auto* id = std::get_if<InstanceId>(&owner)) {
        if (!lookup) throw runtimeFailure("Unbound", "no live world for ; " + id->name, id->name);
        return {lookup(*id).definition};
    }

    const auto* ref = std::get_if<Reference>(&owner);
    if (!ref) throw runtimeFailure("InvalidAddress", "expected an identity before .^");

    const auto* item = definition(*ref);
    if (!item || item->parent.empty()) {
        if (provided(*ref)) provider().symbols.require(ref->name);
        else symbols.require(ref->name);
        throw runtimeFailure("InvalidAddress", "no parent on @" + ref->name, ref->name);
    }
    return {item->parent, false, provided(*ref) ? Layer::universe : symbols.layer};
}

bool Evaluation::provided(const Reference& ref) const {
    if (!provider) return false;
    if (ref.layer == Layer::universe) return true;
    const auto* symbol = symbols.find(ref.name);
    return symbol && symbol->supplied;
}

const Definition* Evaluation::definition(const Reference& ref) const {
    if (ref.layer == Layer::strix && library::identity(ref.name)) {
        const auto& modules = library::modules();
        const auto found = modules.find(ref.name);
        return found == modules.end() ? nullptr : &found->second;
    }
    const auto& source = provided(ref) ? provider().catalog : catalog;
    const auto& entries = source.definitions();
    const auto found = entries.find(ref.name);
    if (found == entries.end()) return nullptr;
    return &found->second;
}

std::optional<Value> Evaluation::member(const Scalar& owner, const std::string& field, ReadSite site) const {
    auto result = lookupMember(owner, field);
    if (!result || (!site.trace && !observed)) return result;

    const auto* scalar = std::get_if<Scalar>(&*result);
    if (!scalar) return result;

    FieldRead read{owner, field, *scalar, site.at ? *site.at : Source{"<read>"}};
    if (site.trace) site.trace->push_back(read);
    if (observed && observed != site.trace) observed->push_back(std::move(read));
    return result;
}

std::optional<Value> Evaluation::lookupMember(const Scalar& owner, const std::string& field) const {
    if (const auto* id = std::get_if<InstanceId>(&owner)) {
        if (!lookup) throw runtimeFailure("Unbound", "no live world for ; " + id->name, id->name);
        const auto& instance = lookup(*id);
        if (const auto* stored = instance.find(field)) return *stored;
        if (relationship) {
            if (const auto target = relationship(*id, field)) return Scalar{*target};
        }
        if (!derive || !catalog.read(instance.definition, field).derived) return {};

        return derive(field, *id);
    }

    if (const auto* ref = std::get_if<Reference>(&owner)) {
        const auto* model = definition(*ref);
        if (!model) {
            if (provided(*ref)) provider().symbols.require(ref->name);
            else symbols.require(ref->name);
            return {};
        }
        const auto* stored = model->find(field);
        if (!stored) return {};
        const auto layer = provided(*ref) ? Layer::universe : symbols.layer;
        if (layer == Layer::world) return *stored;

        // The policy, including any helper it calls, belongs to the
        // Universe which supplied it even if a World reuses its spelling.
        auto result = *stored;
        auto* item = std::get_if<Scalar>(&result);
        auto* policy = item ? std::get_if<Reference>(item) : nullptr;
        if (policy && policy->layer == Layer::world) policy->layer = layer;
        return result;
    }
    return {};
}

} // namespace strix
