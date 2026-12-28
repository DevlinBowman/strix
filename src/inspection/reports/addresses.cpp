// Show what an address denotes. Source bindings keep their original syntax,
// while live identities use the same view as an explicit instance inspection.
#include "inspection/description/description.hpp"
#include "inspection/reports/inspect.hpp"
#include "standard/library.hpp"
#include "inspection/reports/report.hpp"
#include "inspection/catalog.hpp"

#include <ostream>

namespace strix {

static bool authored(std::ostream& out, const World& world, const std::string& name,
                     const std::string& key, const std::string& path) {
    using inspection::Kind;
    const auto& rules = world.rules();
    auto current = name;
    while (!current.empty()) {
        const auto kind = rules.roles().count(current) ? Kind::supplied : Kind::symbol;
        const auto* item = inspection::declaration(world, {kind, current});
        if (!item) return false;

        bool found = false;
        for (const auto& binding : item->bindings) {
            if (binding.key != key) continue;

            out << (binding.ordered ? "    + @" : "    @") << path << " :";
            if (!binding.value.empty()) out << ' ' << binding.value;
            out << '\n';
            for (const auto& row : binding.entries) {
                out << "        ";
                if (!row.key.empty()) out << row.key << " : ";
                out << row.value << '\n';
            }
            found = true;
        }
        if (found || !rules.catalog.instantiable(current)) return found;
        current = item->parent;
    }
    return false;
}

void inspectReference(std::ostream& out, const World& world, const ShowInstance& show, const std::string& name) {
    if (const auto* item = inspection::nativeDeclaration(name)) {
        inspectOpening(out, *item);
        return;
    }

    if (const auto native = library::identity(name)) {
        out << library::describe(native->name);
        return;
    }

    // A blocked expression still has inspectable source. Reading a binding must not demand its result.
    const auto& rules = world.rules();
    const auto path = world.address(name);
    const auto* symbol = rules.symbols.find(path.root);
    if (path.kind == Address::Kind::definition && path.fields.size() == 1 && symbol &&
        !symbol->ready() && authored(out, world, path.root, path.fields.front(), name)) {
        return;
    }

    const auto target = world.resolve(name);
    std::string definition;
    if (const auto* id = std::get_if<InstanceId>(&target.owner)) {
        if (target.field.empty()) {
            if (world.pending().count(*id)) inspectOpening(out, *world.openingRequest(*id));
            else showLive(out, world, show, *id);
            return;
        }

        if (const auto* zone = world.zones().find(*id, target.field)) {
            showCollection(out, world, *zone);
            return;
        }

        if (!target.value && rules.peerGroup(target.field)) {
            rules.symbols.require(target.field);
            out << "(none)\n";
            return;
        }
        definition = world.instance(*id).definition;
    } else if (const auto* ref = std::get_if<Reference>(&target.owner)) {
        const auto& root = ref->name;
        if (target.field.empty()) {
            if (ref->layer == Layer::strix) {
                out << library::describe(root);
                return;
            }
            if (ref->layer == Layer::universe) {
                const auto* item = inspection::declaration(world, {inspection::Kind::supplied, root});
                if (item) inspectOpening(out, *item);
                else printField(out, "@" + name, target.contents(name), false, {});
                return;
            }
            inspect(out, rules, root);
            return;
        }

        const bool showRule = rules.hasClause(root) && target.value &&
                              !std::holds_alternative<Ordered>(*target.value);
        if ((!target.value || showRule) && authored(out, world, root, target.field, name)) return;
        definition = root;
    }

    const auto& value = target.contents(name);
    const SourceLayout layout{{}, {}, &rules.declarations};
    printField(out, "@" + name, value, false, layout, inlineRows(layout, definition, target.field, value));
}

} // namespace strix
