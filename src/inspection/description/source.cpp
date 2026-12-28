// Select whole declarations by their authored locations, including nested
// bindings. Keep independent file-level statements in their original order.
#include "inspection/description/reading.hpp"

#include <algorithm>

namespace strix::inspection {
namespace {

struct Selection {
    const Source& first;
    std::size_t last;

    bool includes(const Source& at) const {
        return at.file == first.file && first.line <= at.line && at.line <= last;
    }

    bool includes(const Annotations& notes) const {
        for (const auto& note : notes) {
            if (includes(note.at)) return true;
        }
        return false;
    }

    bool includes(const Binding& field) const {
        if (includes(field.at) || includes(field.annotations)) return true;
        return includes(field.entries);
    }

    bool includes(const std::vector<Binding>& fields) const {
        return std::any_of(fields.begin(), fields.end(), [&](const auto& field) {
            return includes(field);
        });
    }
};

} // namespace

std::string describeSource(const Rulebook& rules, const Document& items, const Functions& functions,
                           const Source& first, std::size_t last) {
    const Selection selected{first, last};
    std::map<std::size_t, std::string> blocks;
    for (const auto& item : items) {
        if (item.at.file != first.file) continue;

        if (item.openingBindings || item.contribution) {
            for (const auto& field : item.bindings) {
                if (!selected.includes(field)) continue;

                reading::Writer writer{rules};
                writer.statement(field);
                blocks.emplace(field.at.line, std::move(writer.text));
            }
            continue;
        }

        if (!selected.includes(item.at) && !selected.includes(item.annotations)
            && !selected.includes(item.bindings)) continue;

        // Linked rules carry resolved selector lists. Keep authored instances
        // intact, including anonymous requests and unexpanded ID patterns.
        reading::Writer writer{rules};
        const bool rule = !item.instance && rules.roles().count(item.parent);
        writer.declaration(rule ? rules.declarations.at(subject(item)) : item, functions);
        blocks.emplace(item.at.line, std::move(writer.text));
    }

    std::string text;
    for (const auto& [line, block] : blocks) {
        if (!text.empty()) text += '\n';
        text += block;
    }
    return text;
}

} // namespace strix::inspection
