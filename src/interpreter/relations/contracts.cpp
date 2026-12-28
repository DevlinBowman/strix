// Keep type identities scoped to their declaring module. Ordered and keyed
// requirements keep their element and key types when read as ordinary values.
#include "interpreter/relations/contracts.hpp"
#include "interpreter/relations/reader.hpp"
#include "standard/library.hpp"
#include "language/sequences/combine.hpp"
#include "language/values.hpp"

namespace strix::relations {

Scalar Contract::typeOf(const std::string& name) const {
    if (name.empty()) return Atom{"_"};
    return Reference{name, true, primitive(name) ? Layer::world : layer};
}

void Contract::add(const std::string& key, const std::string& type) {
    if (type.find('+') == 0) {
        const Ordered item{typeOf(type.substr(1))};
        rows.push_back({source, key, sequence::pack(item, {"<contract>"})});
    } else {
        rows.push_back({source, key, typeOf(type)});
    }
}

void Contract::schema(const Definition& definition) {
    for (const auto& [name, field] : definition.schema) {
        if (!field.keyType.empty()) {
            const Ordered entry{typeOf(field.keyType), typeOf(field.type)};
            rows.push_back({source, name, sequence::pack(entry, field.at)});
        } else {
            add(name, field.ordered ? "+" + field.type : field.type);
        }
    }
}

void Contract::parameters(const expression::Function& function, std::size_t start) {
    for (auto i = start; i < function.parameters.size(); ++i) {
        const auto& parameter = function.parameters[i];
        const auto& input = function.nodes[parameter.slot];
        add(input.text, parameter.membership.empty() ? input.type : parameter.membership);
    }
}

static Facts declaration(const Evaluation& scope, const Reference& source) {
    const auto& name = source.name;
    scope.symbols.require(name);

    Contract contract{source, scope.symbols.layer};
    const auto function = scope.functions.find(name);
    if (function != scope.functions.end()) {
        contract.parameters(function->second);
        contract.add("->", function->second.output);
    } else if (scope.catalog.instantiable(name)) {
        contract.schema(scope.catalog.definition(name));
    }
    return std::move(contract.rows);
}

Facts Reader::contracts(const Reference& source) const {
    if (view.provided(source)) return declaration(view.provider(), source);
    if (source.layer != Layer::strix || !library::identity(source.name)) return declaration(view, source);

    Contract native{source, Layer::strix};
    if (const auto* operation = library::find(source.name)) {
        native.parameters(operation->signature);
        if (operation->invoke) native.add("->", operation->signature.output);
    } else if (const auto* model = view.definition(source)) {
        native.schema(*model);
    }
    return std::move(native.rows);
}

} // namespace strix::relations
