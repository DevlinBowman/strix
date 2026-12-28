// Walk the retained declarations and opening requests so extension and generated IDs need no second registry.
#include "inspection/description/description.hpp"
#include "inspection/annotations.hpp"
#include "language/sequences/access.hpp"
#include "language/universe/universe.hpp"

namespace strix::inspection {
namespace {

void append(Attachments& result, const std::string& path, const Annotations& notes) {
    for (const auto& note : notes) result.push_back({path, note});
}

void fields(Attachments& result, const std::string& path, const std::vector<Binding>& bindings) {
    for (const auto& entry : bindings) {
        auto key = entry.key;
        if (key.find(';') == 0) key.erase(0, key.find_first_not_of(" \t", 1));
        const auto target = path + "." + key;
        append(result, target, entry.annotations);
        if (!entry.ordered) fields(result, target, entry.entries);
    }
}

void collect(Attachments& result, const std::string& path, const Declaration& item) {
    append(result, path, item.annotations);
    fields(result, path, item.bindings);
}

Value resolve(const World& world, const Annotation& note) {
    const auto& text = note.value;
    if (text.empty()) return Scalar{true};
    if (text.front() == '@') {
        const auto path = text.substr(1);
        return world.resolve(path).contents(path);
    }

    const auto type = literalType(text);
    if (type.empty()) return Scalar{text};
    return scalar(world.rules().catalog, type, text, note.at);
}

// A position belongs to the current list, which a child or a live copy can reorder.
// Follow the selected reference before looking for notes on its remaining fields.
std::string rowPath(const World& world, const std::string& path) {
    if (path.empty() || path.back() == '.') return {};

    std::string owner;
    std::size_t start = 0;
    while (start < path.size()) {
        const auto dot = path.find('.', start);
        const auto part = path.substr(start, dot - start);
        if (part.empty()) return {};

        if (!owner.empty() && literalType(part) == "Integer") {
            const Source at{"<inspection>"};
            const auto rows = world.resolve(owner).contents(owner);
            if (!std::holds_alternative<Ordered>(rows)) return {};

            const auto selected = sequence::select(rows, number(part, at), {}, at);
            const auto* value = std::get_if<Scalar>(&selected);
            if (!value) return {};

            if (const auto* ref = std::get_if<Reference>(value)) {
                if (ref->layer != Layer::world) return {};
                owner = ref->name;
            } else if (const auto* id = std::get_if<InstanceId>(value)) {
                owner = id->name;
            } else {
                return {};
            }
        } else {
            if (!owner.empty()) owner += ".";
            owner += part;
        }

        if (dot == std::string::npos) break;
        start = dot + 1;
    }
    return owner;
}

} // namespace

// Completion can stop at the mark itself. A signed number after the dot is a position.
bool annotationAddress(const std::string& word) {
    if (word.empty() || word.front() != '@') return false;

    const auto dot = word.rfind('.');
    if (dot == std::string::npos || dot + 1 == word.size()) return false;
    const auto mark = word[dot + 1];
    if (mark != '-' && mark != '%') return false;

    return dot + 2 == word.size() || identifier(word.substr(dot + 2));
}

Attachments annotations(const World& world) {
    Attachments result;
    for (const auto& item : diagnosticDefinitions()) collect(result, "Strix." + item.name, item);
    for (const auto& item : readingDefinitions()) collect(result, "Strix." + item.name, item);
    for (const auto& [name, notes] : world.rules().bindingNotes) append(result, name, notes);
    for (const auto& [name, item] : world.rules().universe->module().definitions) {
        collect(result, name, item);
    }
    for (const auto& [name, item] : world.rules().declarations) collect(result, name, item);
    const auto opening = [&](const InstanceId& id) {
        if (const auto* item = world.openingRequest(id)) collect(result, id.name, *item);
    };
    for (const auto& [id, item] : world.instances()) opening(id);
    for (const auto& [id, index] : world.pending()) opening(id);
    return result;
}

static void addOwners(std::vector<std::string>& result, const World& world, const Scalar& owner,
                      const std::string& field) {
    const auto suffix = field.empty() ? "" : "." + field;
    std::string type;
    if (const auto* id = std::get_if<InstanceId>(&owner)) {
        if (id->name + suffix != result.front()) result.push_back(id->name + suffix);
        if (!world.instances().count(*id)) return;

        type = world.instance(*id).definition;
    } else if (const auto* ref = std::get_if<Reference>(&owner)) {
        if (ref->layer != Layer::world) return;
        type = ref->name;
    }

    const auto& catalog = world.rules().catalog;
    while (!type.empty()) {
        if (type + suffix != result.front()) result.push_back(type + suffix);
        if (!catalog.instantiable(type)) break;

        type = catalog.definition(type).parent;
    }
}

// Prefer notes on the actual field over those on a referenced operation or zone.
// Lookup and completion share this order without copying annotations into the World.
std::vector<std::string> annotationOwners(const World& world, const std::string& path) {
    std::vector<std::string> result{path};
    const auto subject = addressPath(path) ? path : rowPath(world, path);
    if (!addressPath(subject)) return result;

    const auto route = world.address(subject);
    const bool live = route.kind == Address::Kind::instance && world.instances().count({route.root});
    const bool data = route.kind == Address::Kind::definition && world.rules().catalog.instantiable(route.root);
    if (!live && !data) return result;

    const auto location = world.resolve(subject);
    addOwners(result, world, location.owner, location.field);
    if (!location.field.empty() && location.value) {
        const auto* target = std::get_if<Scalar>(&*location.value);
        if (target) addOwners(result, world, *target, {});
    }
    return result;
}

static const Annotation* findNote(const Attachments& entries, const std::string& owner,
                                  const std::string& key) {
    const Annotation* match = nullptr;
    for (const auto& [path, note] : entries) {
        if (path != owner || note.mark + note.key != key) continue;
        if (match && match->value != note.value) note.at.fail("ambiguous annotation @" + owner + "." + key);
        match = &note;
    }
    return match;
}

Value annotation(const World& world, const std::string& address) {
    const auto name = address.substr(address.find('@') == 0 ? 1 : 0);
    const auto dot = name.rfind('.');
    const auto path = name.substr(0, dot);
    const auto key = name.substr(dot + 1);
    const auto entries = annotations(world);
    if (const auto* direct = findNote(entries, path, key)) return resolve(world, *direct);

    for (const auto& owner : annotationOwners(world, path)) {
        if (owner == path) continue;
        if (const auto* match = findNote(entries, owner, key)) return resolve(world, *match);
    }
    throw std::runtime_error("unknown annotation @" + name);
}

} // namespace strix::inspection
