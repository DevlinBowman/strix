// Describe only the contributions attached to this declaration. Inherited and live values stay separate.
#include "inspection/description/reading.hpp"
#include "standard/library.hpp"
#include "frontend/source/output.hpp"
#include "language/values.hpp"
#include "language/universe/universe.hpp"

namespace strix::inspection::reading {
namespace {

std::string supplied(const Binding& field) {
    if (field.ordered) {
        Words entries;
        for (const auto& row : field.entries) entries.push_back(supplied(row));
        return ordered(entries);
    }
    if (!field.original.empty()) return say("External", {field.original});
    return field.value;
}

std::string requirement(const Binding& field, const Rulebook& rules) {
    if (!field.arrow.empty()) return "RelationshipRequirement";
    if (field.live) return "LiveRequirement";
    if (field.ordered) return "OrderedRequirement";

    const auto type = field.value.substr(1);
    if (strata::clauseTypes().count(type)) return "ClauseRequirement";
    if (rules.catalog.instantiable(type)) return "ReferenceRequirement";
    return "PropertyRequirement";
}

} // namespace

void Writer::line(int depth, const std::string& value) {
    text += std::string(depth * 4, ' ') + value + "\n";
}

void Writer::notes(int depth, const Annotations& entries) {
    for (const auto& note : entries) {
        const auto& value = note.original.empty() ? note.value : note.original;
        if (note.mark == '-') line(depth, say("Metadata", {note.key, value}));
        else if (value.empty()) line(depth, say("Classification", {note.key}));
        else line(depth, say("ClassificationValue", {note.key, value}));
    }
}

void Writer::statement(const Binding& field) {
    if (!field.arrow.empty()) {
        line(0, relationship(field, false));
    } else if (library::output(field.key)) {
        const auto value = supplied(field);
        const auto call = outputStatement(field.value, field.at) ? value : field.key + " " + value;
        line(0, say("OutputStatement", {call}));
    } else if (field.ordered) {
        line(0, say("OrderedData", {field.key, supplied(field)}));
    } else if (field.value.find('@') == 0 && field.original.empty()) {
        line(0, say("CaptureBinding", {field.key, field.value.substr(1)}));
    } else {
        line(0, say("AliasBinding", {field.key, supplied(field)}));
    }
    notes(1, field.annotations);
}

void Writer::data(const Binding& field, bool instance) {
    const auto& name = field.key;
    if (!instance && field.value.find('^') == 0) {
        line(1, say(requirement(field, rules), {name, field.value.substr(1)}));
    } else if (!field.arrow.empty()) {
        line(1, say("RelationshipValue", {name, field.value}));
    } else if (field.value.empty() && !field.ordered) {
        line(1, say("Table", {name}));
        for (const auto& row : field.entries) {
            if (row.key.find('^') == 0) {
                line(2, say("TableRequirement", {row.key.substr(1), row.value.substr(1)}));
            } else {
                line(2, say("TableEntry", {row.key, supplied(row)}));
            }
            notes(3, row.annotations);
        }
    } else {
        const auto form = instance ? "PropertyInitialValue" : "PropertyDefault";
        line(1, say(form, {name, supplied(field)}));
    }
    notes(2, field.annotations);
}

void Writer::declaration(const Declaration& item, const Functions& functions) {
    if (!item.result.empty()) return function(item, functions.at(item.name));

    const auto contract = rules.roles().find(item.parent);
    if (!item.instance && contract != rules.roles().end()) return rule(item, contract->second);

    if (item.instance) {
        if (item.name != "_") line(0, say("Instance", {item.name, item.parent}));
        else if (item.allocated.empty()) line(0, say("AnonymousInstance", {item.parent}));
        else line(0, say("AllocatedInstance", {item.parent, item.allocated}));
    } else if (item.parent.empty()) {
        line(0, say("Definition", {item.name}));
    } else {
        line(0, say("DerivedDefinition", {item.name, item.parent}));
    }

    notes(1, item.annotations);
    for (const auto& field : item.bindings) {
        if (!only || only == &field) data(field, item.instance);
    }
}

} // namespace strix::inspection::reading
