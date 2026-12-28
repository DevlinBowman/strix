// Session questions and authored functions project the same information
// from a resolved field without treating its contents as its owner.
#include "interpreter/evaluation.hpp"
#include "language/relations/location.hpp"
#include "standard/library.hpp"
#include "frontend/requests.hpp"
#include "language/values.hpp"

namespace strix {

Reference Evaluation::selected(const std::string& name, const Source& at) const {
    if (primitive(name)) return {name, true};
    if (auto native = library::identity(name)) {
        native->selected = true;
        return *native;
    }
    if (symbols.find(name)) {
        symbols.require(name);
        return {name, true, symbols.layer};
    }
    if (provider && provider().symbols.external().count(name)) return {name, true, Layer::universe};
    at.fail("unknown concept ^" + name, "Undefined", Phase::runtime);
}

Value Location::contents(const std::string& path) const {
    if (value) return *value;
    if (field.empty()) return owner;
    throw runtimeFailure("Unbound", "missing field at @" + path, path);
}

static bool hasField(const Evaluation& view, const Scalar& owner, const std::string& key) {
    const auto& catalog = view.catalog;
    if (const auto* id = std::get_if<InstanceId>(&owner)) {
        const auto& object = view.lookup(*id);
        if (object.find(key) || catalog.read(object.definition, key).derived) return true;

        return view.member(owner, key).has_value();
    }
    const auto* ref = std::get_if<Reference>(&owner);
    const auto* model = ref ? view.definition(*ref) : nullptr;
    return model && model->schema.count(key);
}

Value Evaluation::projectValue(const Request& input, const Location& target) const {
    const auto& result = input.projection;
    if (result == "exists") return Scalar{true};

    const auto value = target.contents(input.path);
    if (result.empty() || result == "value") return value;
    if (result == "owner" || result == "key") {
        if (target.field.empty()) throw runtimeFailure("InvalidAddress", "expected a field before ?" + result, input.path);

        if (result == "owner") return target.owner;
        return Scalar{Atom{target.field}};
    }

    const auto* scalar = std::get_if<Scalar>(&value);
    if (!scalar) throw runtimeFailure("InvalidOperand", "cannot request ?" + result + " on a table", input.path);
    if (result == "has") return Scalar{hasField(*this, *scalar, input.argument)};
    if (result == "type" || result == "concept") {
        const auto type = typeOf(*scalar, {"<request>"});
        const auto* ref = std::get_if<Reference>(scalar);
        return Scalar{Reference{type, true, ref ? ref->layer : Layer::world}};
    }
    if (result == "id") {
        if (std::holds_alternative<InstanceId>(*scalar) || std::holds_alternative<Reference>(*scalar)) return value;
        throw runtimeFailure("InvalidOperand", "expected an identity at " + input.path, input.path);
    }
    throw runtimeFailure("Unsupported", "unknown request ?" + result);
}

} // namespace strix
