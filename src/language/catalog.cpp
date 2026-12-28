// Resolve schema questions and required fields identically for compilation and evaluation.
#include "language/values.hpp"

namespace strix {

const Definition& Catalog::definition(const std::string& name) const {
    const auto item = records.find(name);
    if (item == records.end()) throw runtimeFailure("Undefined", "unknown definition " + name, name);

    return item->second;
}

bool Catalog::knows(const std::string& name) const {
    return records.count(name) || external.count(name);
}

bool Catalog::instantiable(const std::string& name) const {
    return records.count(name) && !external.count(name);
}

bool Catalog::is(const std::string& name, const std::string& category) const {
    const auto role = external.find(name);
    if (role != external.end()) {
        if (role->second.empty()) return false;
        return name == category || role->second == category;
    }

    auto current = records.find(name);
    while (current != records.end()) {
        if (current->first == category) return true;
        current = records.find(current->second.parent);
    }

    return false;
}

// A host can require complete static data without allocating a live ID.
void requireFields(const Definition& model, const Fields& values,
                   const std::string& subject, const Source& at) {
    for (const auto& [key, field] : model.schema) {
        if (!values.count(key)) at.fail("missing " + key + " on " + subject, "Unbound", Phase::runtime);
    }
}

const Fields& Catalog::boundValues(const std::string& name) const {
    const auto& model = definition(name);
    requireFields(model, model.values, name, model.at);

    return model.values;
}

void Catalog::observeRelationship(const std::string& base, const std::string& key) {
    observed[key].insert(base);
}

// A stored field takes precedence. A host can supply an additional live
// read without changing what a definition must supply at creation.
void Catalog::declareProperty(const std::string& name, const std::string& subject, const std::string& result) {
    properties.emplace(name, Property{subject, result});
}

void Catalog::provideRelationship(const std::string& key, const std::string& type) {
    provided.emplace(key, type);
}

ReadContract Catalog::read(const std::string& base, const std::string& field,
                           const std::string& expected, bool live) const {
    const auto record = records.find(base);
    if (record == records.end()) return {Evidence::pending};

    const auto check = [&](const std::string& type, bool derived) {
        const bool compatible = expected.empty() || type == expected || is(type, expected);
        return ReadContract{compatible ? Evidence::satisfied : Evidence::incompatible, type, derived};
    };

    const auto& schema = record->second.schema;
    const auto stored = schema.find(field);
    if (stored != schema.end()) {
        if (!stored->second.keyType.empty()) return {Evidence::incompatible};
        if (stored->second.ordered) {
            if (expected == "+" || stored->second.type.empty()) {
                if (!expected.empty() && expected.front() != '+') return {Evidence::incompatible};
                return {Evidence::satisfied, "+" + stored->second.type};
            }
            return check("+" + stored->second.type, false);
        }
        return check(stored->second.type, false);
    }

    const auto link = provided.find(field);
    if (live && link != provided.end()) {
        auto result = check(link->second, false);
        result.provided = true;
        return result;
    }

    // An observed relationship can satisfy a live read on this path. It
    // cannot establish a universal field type from a single individual.
    if (live && observed.count(field)) {
        for (const auto& model : observed.at(field)) {
            if (is(model, base) || is(base, model)) return {Evidence::pending};
        }
    }

    const auto property = properties.find(field);
    if (!live || property == properties.end() || !is(base, property->second.subject)) {
        return {Evidence::missing};
    }
    return check(property->second.result, true);
}

} // namespace strix
