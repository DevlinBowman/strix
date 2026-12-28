// Resolve a terminal address against this world, including IDs allocated
// after linking. Follow the same field values the expression evaluator uses.
#include "runtime/world.hpp"
#include "standard/library.hpp"

namespace strix {

Address World::address(const std::string& name) const {
    if (!addressPath(name)) throw runtimeFailure("InvalidAddress", "invalid reference @" + name);

    const auto live = [&](const std::string& root) {
        return objects.count({root}) || deferred.count({root});
    };
    const auto local = [&](const std::string& root) { return names.count(root); };
    auto path = book->symbols.address(name, local, live);
    if (path.kind == Address::Kind::definition) {
        if (const auto* zone = locations.shared(path.root)) {
            path.kind = Address::Kind::instance;
            path.root = zone->id.name;
        }
    }
    return path;
}

Location World::resolve(const std::string& name, Resolution* evidence) const {
    return locate(identify(address(name)), name, evidence);
}

// Resolve the name now, retaining the path so each later read follows the
// original binding in the caller's live or projected World.
Locator World::locator(const std::string& name) const {
    const auto path = address(name);
    if (path.kind == Address::Kind::unresolved) throw runtimeFailure("Undefined", "unknown subject " + name, name);

    auto source = std::make_shared<const Subject>(identify(path));
    return [source, name](const World& state) {
        return state.locate(*source, name);
    };
}

Derivation World::reader(const std::string& name) const {
    return [find = locator(name), name](const World& state) {
        return find(state).contents(name);
    };
}

Subject World::identify(const Address& path) const {
    if (path.kind == Address::Kind::local) {
        auto result = names.at(path.root);
        result.fields.insert(result.fields.end(), path.fields.begin(), path.fields.end());
        return result;
    }

    Scalar root = library::identity(path.root).value_or(Reference{path.root});
    if (path.kind == Address::Kind::instance) root = InstanceId{path.root};
    return {Value{root}, path.fields};
}

Location World::locate(const Subject& subject, const std::string& name, Resolution* evidence) const {
    Location result{Atom{name}};
    if (const auto* read = std::get_if<Derivation>(&subject.root)) {
        result.value = (*read)(*this);
    } else if (const auto* query = std::get_if<Question>(&subject.root)) {
        result.value = answers(*query);
    } else if (const auto* group = std::get_if<Population>(&subject.root)) {
        result.value = members(*group);
    } else if (const auto* query = std::get_if<Lowest>(&subject.root)) {
        result.owner = select(*query);
    } else {
        const auto& root = std::get<Value>(subject.root);
        if (const auto* scalar = std::get_if<Scalar>(&root)) result.owner = *scalar;
        else result.value = root;
    }

    const auto context = evaluation(evidence ? &evidence->decisions : nullptr);
    const ReadSite site{nullptr, evidence ? &evidence->reads : nullptr};
    for (const auto& field : subject.fields) {
        if (result.value && std::holds_alternative<Ordered>(*result.value)) {
            result = Location{context.namedRow(std::get<Ordered>(*result.value), field)};
            continue;
        }

        if (result.value || !result.field.empty()) {
            const auto* value = result.value ? std::get_if<Scalar>(&*result.value) : nullptr;
            if (!value) throw MissingSubject("cannot follow ." + field + " in @" + name, name);
            result.owner = *value;
        }
        if (!std::holds_alternative<Reference>(result.owner) && !std::holds_alternative<InstanceId>(result.owner)) {
            throw MissingSubject("cannot follow ." + field + " in @" + name, name);
        }

        if (field == "^") {
            result = Location{context.parent(result.owner)};
            continue;
        }
        result.field = field;
        result.value = context.member(result.owner, field, site);
    }
    return result;
}

} // namespace strix
