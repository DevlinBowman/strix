// Collect declarations before linking so forward references and deferred openings retain their source.
#include "compiler/expressions/functions.hpp"
#include "compiler/declarations/collect.hpp"
#include "language/values.hpp"
#include "standard/library.hpp"

#include <utility>

namespace strix {

Module collect(Document source, const NativeNames& native, ExternalBindings bindings, Layer layer) {
    Module module{{}, {}, Symbols(native), {}, bindings};
    module.symbols.layer = layer;
    module.output = takeOutput(source);
    mergeRelationships(source);

    for (auto& item : source) {
        if (item.openingBindings) {
            for (auto& field : item.bindings) module.subjects.push_back(std::move(field));
            continue;
        }
        if (item.name == "S" || item.name == "Strix" || item.name.find("Strix.") == 0 || library::qualified(item.name)) item.at.fail("reserved library name " + item.name);
        if (!item.instance && primitive(item.name)) item.at.fail("reserved type " + item.name);
        for (auto& field : item.bindings) {
            field.references = conceptReferences(field.value);
        }
        if (item.instance) {
            module.opening.push_back(std::move(item));
            continue;
        }

        module.symbols.observe(item, bindings);
        const auto added = module.definitions.try_emplace(subject(item), std::move(item));
        if (!added.second) {
            const auto& first = added.first->second.at;
            item.at.fail("duplicate definition " + item.name + ", first at " + first.location());
        }
    }

    expandOpenings(module);
    module.functions = readFunctions(module.definitions, module.symbols);
    module.symbols.resolve();
    return module;
}

} // namespace strix
