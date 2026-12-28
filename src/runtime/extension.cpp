// Resolve live aliases for an extension and publish the replacement program only after validation.
#include "runtime/world.hpp"

#include <iterator>
#include <utility>

namespace strix {

Document World::extensionSource(Document additions) const {
    // A contribution can name an existing alias. Resolve it before linking
    // so the rulebook retains an identity even if the alias is rebound.
    const auto expand = [&](std::string& token) {
        if (token.find('@') != 0 || !bound(token.substr(1))) return;
        const auto value = resolve(token.substr(1)).contents(token);
        const auto* scalar = std::get_if<Scalar>(&value);
        const auto* id = scalar ? std::get_if<InstanceId>(scalar) : nullptr;
        if (!id) throw runtimeFailure("InvalidOperand", "expected an individual at " + token);
        token = "@" + id->name;
    };
    for (auto& item : additions) {
        if (!item.contribution) continue;
        auto& field = item.bindings.front();
        const auto split = field.key.rfind('.');
        if (split == std::string::npos) field.at.fail("expected a relationship path", "InvalidOperand", Phase::runtime);

        auto owner = field.key.substr(0, split);
        expand(owner);
        field.key = owner + field.key.substr(split);
        if (!field.arrow.empty()) expand(field.value);
    }

    Document source;
    for (const auto& name : book->order) {
        if (book->declarations.count(name)) source.push_back(book->declarations.at(name));
    }

    const auto first = source.size();
    source.insert(source.end(), opening.begin(), opening.end());
    for (const auto& [id, origin] : opened) {
        auto& request = source.at(first + origin.index);
        if (request.name == "_") request.allocated = id.name;
    }

    source.insert(source.end(), std::make_move_iterator(additions.begin()),
                  std::make_move_iterator(additions.end()));

    return source;
}

void World::install(Program program) {
    World candidate = *this;
    candidate.book = std::move(program.rules);
    candidate.opening = std::move(program.opening);
    for (const auto& [name, binding] : names) {
        if (candidate.book->symbols.find(name)) throw runtimeFailure("InvalidDeclaration", "cannot shadow " + name, name);
    }

    // Recheck existing openings when a later file supplies a contract or
    // an additional link. Keep all intervening action results intact.
    for (const auto& [id, origin] : opened) {
        const auto& updated = candidate.opening.at(origin.index);
        const auto& symbols = candidate.rules().symbols;
        symbols.require(subject(updated));
        const auto fields = candidate.rules().catalog.realize(updated);
        auto& instance = candidate.objects.at(id);
        for (const auto& [key, value] : fields) {
            if (!instance.changed(key)) instance.fields.insert_or_assign(key, value);
        }
    }
    candidate.open(opening.size());
    candidate.validate(candidate.evaluation());
    candidate.bindOpening(program.subjects);

    *this = std::move(candidate);
}

} // namespace strix
