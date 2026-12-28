// Display the authored notation separately from realized records and their current values.
#include "inspection/reports/inspect.hpp"

#include <ostream>

namespace strix {

static void notes(std::ostream& out, const Annotations& annotations, const std::string& indent) {
    const Annotation* previous = nullptr;
    for (const auto& note : annotations) {
        const bool continuation = previous && previous->mark == note.mark &&
                                  previous->at.file == note.at.file && previous->at.line == note.at.line;
        if (continuation) {
            out << " | ";
        } else {
            if (previous) out << '\n';
            out << indent << note.mark << ' ';
        }

        out << note.key;
        if (!note.value.empty()) out << " : " << (note.original.empty() ? note.value : note.original);
        previous = &note;
    }
    if (previous) out << '\n';
}

static void bindings(std::ostream& out, const std::vector<Binding>& fields,
                     const SourceLayout& layout, std::size_t indent, std::size_t first = 0) {
    for (auto i = first; i < fields.size(); ++i) {
        const auto& field = fields[i];
        if (!layout.field && i > first && field.inlineRecord && fields[i - 1].inlineRecord) out << '\n';
        if (layout.field) layout.field(field.key);
        out << layout.indent << std::string(indent, ' ');
        if (field.inlineRecord && layout.declarations) {
            const auto& record = layout.declarations->at(field.value.substr(1));
            const auto name = record.name.substr(record.name.rfind('.') + 1);
            out << name << " : ^" << record.parent << '\n';
            const auto nested = layout.indent + std::string(indent + 4, ' ');
            notes(out, field.annotations, nested);
            notes(out, record.annotations, nested);
            bindings(out, record.bindings, layout, indent + 4);
            continue;
        }

        if (field.ordered && field.key.empty()) {
            out << field.original << '\n';
            continue;
        }
        if (field.ordered) out << "+ ";
        if (field.live && field.value.find('^') == 0) out << "; ";
        out << field.key;
        if (!field.arrow.empty()) out << " " << field.arrow;
        else if (!field.key.empty() && field.key != "->") out << " :";
        if (!field.value.empty()) {
            if (!field.key.empty()) out << ' ';
            out << (field.original.empty() ? field.value : field.original);
        }
        out << '\n';

        notes(out, field.annotations, layout.indent + std::string(indent + 4, ' '));
        if (!field.entries.empty()) bindings(out, field.entries, layout, indent + 4);
    }
}

static bool matchesRows(const Binding& field, const Ordered& items) {
    if (!field.ordered || field.entries.size() != items.size()) return false;

    bool nested = false;
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto* ref = std::get_if<Reference>(&items[i]);
        if (!ref || ref->selected || ref->layer != Layer::world) return false;
        if (field.entries[i].value != "@" + ref->name) return false;
        if (field.entries[i].inlineRecord) nested = true;
    }
    return nested;
}

// Reuse authored rows only when their identities still match the live list in order.
// An override, a reordering or a different count must show the current values.
const Binding* inlineRows(const SourceLayout& layout, const std::string& owner,
                          const std::string& key, const Value& value) {
    const auto* items = std::get_if<Ordered>(&value);
    if (!layout.declarations || !items || items->empty()) return nullptr;

    auto found = layout.declarations->find(owner);
    while (found != layout.declarations->end()) {
        for (const auto& field : found->second.bindings) {
            if (field.key == key) return matchesRows(field, *items) ? &field : nullptr;
        }
        found = layout.declarations->find(found->second.parent);
    }
    return nullptr;
}

void sourceRows(std::ostream& out, const Binding& field, const SourceLayout& layout) {
    out << '\n';
    bindings(out, field.entries, layout, 8);
}

std::string declarationHead(const Declaration& item) {
    if (item.instance) return instanceHead({item.name}, item.parent);

    const auto head = ":: " + item.name;
    if (!item.question.empty()) return head + " ? " + item.question;
    if (!item.result.empty()) return head + " -> " + item.result;
    return head + (item.parent.empty() ? " _" : " ^" + item.parent);
}

void source(std::ostream& out, const Declaration& item, const SourceLayout& layout) {
    out << layout.indent << declarationHead(item) << '\n';
    notes(out, item.annotations, layout.indent + "    ");
    bindings(out, item.bindings, layout, 4, item.headerBindings());
}

} // namespace strix
