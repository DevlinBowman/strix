// Resolve live endpoints and enumerate the sources available in this
// World. The language matcher also works on declarations before a run.
#include "discovery/relations/traversal.hpp"
#include "interpreter/relations/match.hpp"
#include "standard/library.hpp"

namespace strix {

Facts World::facts(const Question& query, ReadSite site) const {
    const auto resolve = [&](const RelationshipEndpoint& endpoint) -> Scalar {
        if (const auto* scalar = std::get_if<Scalar>(&endpoint)) {
            if (const auto* id = std::get_if<InstanceId>(scalar)) instance(*id);
            return *scalar;
        }

        const auto& subject = *std::get<std::shared_ptr<const Subject>>(endpoint);
        const auto value = locate(subject, query.path).contents(query.path);
        const auto* scalar = std::get_if<Scalar>(&value);
        if (!scalar) throw runtimeFailure("InvalidOperand", "expected one endpoint for " + query.path, query.path);

        return *scalar;
    };

    const auto view = evaluation();
    const relations::Traversal links{*this, view, site};
    std::optional<Scalar> target;
    if (query.target) target = resolve(*query.target);

    relations::Search search{links, query.path, std::move(target), query.symmetric};
    if (query.source) {
        search.inspect(resolve(*query.source));
        return std::move(search.rows);
    }

    const auto& first = search.first();
    for (const auto& [id, index] : deferred) {
        const auto& item = opening.at(index);
        for (const auto& field : item.bindings) {
            if (field.key == first || first == "_") book->symbols.require(subject(item));
        }
    }

    for (const auto& [id, instance] : objects) search.inspect(id);
    for (const auto& name : book->order) {
        if (links.offers(name, first)) search.inspect(Reference{name});
    }
    for (const auto& [name, role] : book->roles()) {
        const Reference source{name};
        const auto* model = view.definition(source);
        if (model && (first == "_" || model->find(first))) search.inspect(source);
    }
    for (const auto& [name, module] : library::modules()) {
        if (first == "_" || module.find(first)) search.inspect(Reference{name, false, Layer::strix});
    }
    return std::move(search.rows);
}

} // namespace strix
