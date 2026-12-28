// Share parameter names with the prompt and derive operand suggestions from
// the compiled signature, including live membership and addressed values.
#include "inspection/description/description.hpp"
#include "inspection/catalog.hpp"
#include "application/completion/options.hpp"
#include "standard/library.hpp"
#include "language/values.hpp"

namespace strix::completion {

void fields(Menu& menu, const World& world, const InstanceId& id, const std::string& root) {
    const auto& object = world.instance(id);
    for (const auto& [field, value] : object.fields) menu.add(root + field);

    for (const auto& [key, zone] : world.zones().all()) {
        if (zone.owner == id) menu.add(root + zone.name, zoneHead(zone));
    }

    for (const auto& name : world.rules().derivedFields(object.definition)) menu.add(root + name);
}

void addresses(Menu& menu, const World& world) {
    const auto& rules = world.rules();
    for (const auto& [name, entry] : library::declarations()) {
        const auto word = menu.prefix.find("@Str") == 0 ? "Strix" + name.substr(1) : name;
        menu.add("@" + word, entry.description);
    }

    if (menu.prefix.find("@Strix.") == 0) {
        for (const auto& item : inspection::readingDefinitions()) menu.add("@Strix." + item.name);
        for (const auto& item : diagnosticDefinitions()) menu.add("@Strix." + item.name);
    }

    for (const auto& [name, binding] : world.bindings()) menu.add("@" + name);
    for (const auto& [id, item] : world.instances()) menu.instance(world, id);
    for (const auto& [name, symbol] : rules.symbols.all()) {
        if (name.front() != ';' && symbol.defined()) menu.add("@" + name);
    }

    const auto dot = menu.prefix.rfind('.');
    if (dot == std::string::npos || dot <= 1) return;

    const auto root = menu.prefix.substr(0, dot + 1);
    const auto location = world.resolve(menu.prefix.substr(1, dot - 1));
    if (location.value && std::holds_alternative<Ordered>(*location.value)) {
        const Evaluation view{rules.functions, rules.catalog, rules.symbols};
        for (const auto& [key, row] : view.namedRows(std::get<Ordered>(*location.value))) {
            if (row) menu.add(root + key);
        }
        return;
    }

    const auto* owner = &location.owner;
    if (!location.field.empty()) {
        if (!location.value) return;
        owner = std::get_if<Scalar>(&*location.value);
        if (!owner) return;
    }

    if (const auto* id = std::get_if<InstanceId>(owner)) {
        return fields(menu, world, *id, root);
    }

    const auto* ref = std::get_if<Reference>(owner);
    if (!ref) return;

    if (rules.catalog.instantiable(ref->name)) {
        const auto& record = rules.catalog.definition(ref->name);
        for (const auto& [key, field] : record.schema) menu.add(root + key);
        return;
    }

    const auto decl = rules.declarations.find(ref->name);
    if (decl == rules.declarations.end()) return;

    for (const auto& binding : decl->second.bindings) menu.add(root + binding.key);
}

void context(Menu& menu, const World& world, const Words& words) {
    if (words.size() == 2) {
        const auto& name = words.back();
        const auto rule = name.substr(name.front() == '@' ? 1 : 0);
        if (!world.rules().selectsSubjects(rule)) return;

        for (const auto& [id, item] : world.instances()) menu.instance(world, id);
        return;
    }
    if (words.size() != 1) return;

    const bool qualified = menu.prefix.find('@') == 0;
    Menu targets;
    targets.prefix = qualified ? menu.prefix : "@" + menu.prefix;
    addresses(targets, world);
    for (const auto& [name, symbol] : world.rules().symbols.all()) {
        if (!symbol.defined() && name.front() != ';') targets.add("@" + name, inspection::status(symbol));
    }

    for (auto& option : targets.items) {
        if (!qualified) option.word.erase(0, 1);
        menu.items.push_back(std::move(option));
    }
}

void parameter(Menu& menu, const World& world, const expression::Function& body, std::size_t index) {
    if (index >= body.parameters.size()) return;
    const auto& input = body.parameters[index];
    const auto& node = body.nodes[input.slot];
    const auto& type = input.membership.empty() ? node.type : input.membership;
    const bool more = index + 1 < body.parameters.size();
    menu.hint = node.text + (type.empty() ? "" : " : " + library::annotation(type));

    if (type == "Boolean") {
        menu.add("true", node.text, more);
        menu.add("false", node.text, more);
    }

    const auto& rules = world.rules();
    if (primitive(type)) {
        if (menu.prefix.find('@') != 0) return;
        for (const auto& [id, item] : world.instances()) {
            if (world.address(id.name).kind != Address::Kind::instance) continue;
            for (const auto& [field, value] : item.fields) {
                const auto contract = rules.catalog.read(item.definition, field, type);
                if (contract.evidence == Evidence::satisfied) menu.add("@" + id.name + "." + field, node.text, more);
            }
        }
        return;
    }

    for (const auto& [id, instance] : world.instances()) {
        if (!input.membership.empty() && !world.matches(input.membership, id)) continue;
        if (!node.type.empty() && !rules.catalog.is(instance.definition, node.type)) continue;
        menu.instance(world, id, more);
    }
    if (input.live) return;

    for (const auto& [name, entry] : rules.symbols.all()) {
        if (!entry.ready() || name.front() == ';') continue;
        if (type.empty() || rules.catalog.is(name, type)) menu.add("@" + name, node.text, more);
    }
}

} // namespace strix::completion
