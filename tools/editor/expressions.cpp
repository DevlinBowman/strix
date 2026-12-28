// Walk each resolved operand backwards from its last field to its root.
// The parser has already chosen between a qualified name, a local and a live ID.
#include "index.hpp"
#include "frontend/source/input.hpp"

namespace strix::editor {
using namespace expression;

static void operand(const Index& index, const Function& body, Slot slot, Span site) {
    while (true) {
        const auto& node = body.nodes[slot];
        if (node.kind != Kind::field && node.kind != Kind::parent) break;

        slot = node.inputs.front();
        const auto& base = body.nodes[slot];
        const auto start = site.start + site.length - node.text.size();
        const Span member{site.at, start, node.text.size()};
        if (node.kind == Kind::field) {
            index.field(member, base.type, node.text, base.mayBeLive());
        } else {
            index.reference(member, node.type);
        }

        if (start == site.start) return;
        site.length = start - site.start - 1;
    }

    const auto& root = body.nodes[slot];
    if (root.kind == Kind::input && root.text.front() == '^') {
        index.reference(site, root.text.substr(1));
    } else if (root.kind == Kind::local || root.kind == Kind::input) {
        if (root.at.valueColumn && slot == body.subject && index.rules) {
            index.reference(site, index.rules->selector(body.name));
        } else {
            link(site, index.source.key(root.at, root.text));
        }
    } else if (root.kind == Kind::instance) {
        index.reference(site, "; " + root.text);
    } else if (root.kind == Kind::reference || root.kind == Kind::call) {
        index.reference(site, root.text);
    }
}

static std::size_t expressionStart(const Function& body, const Source& at, const std::string& row) {
    // Compact predicates already carry an absolute column in the occurrence.
    if (body.at.valueColumn && at.line == body.at.line) return 0;

    const auto first = row.find_first_not_of(" \t");
    if (body.action() && at.line != body.at.line) return first;
    if (row.compare(first, 2, "->") == 0) return row.find_first_not_of(" \t", first + 2);
    if (!bindingInput(row)) return first;

    return row.find_first_not_of(" \t", row.find(':') + 1);
}

void Index::expressions(const Functions& bodies) const {
    const auto& functions = rules ? rules->functions : bodies;
    for (const auto& [name, body] : bodies) {
        for (const auto& use : body.occurrences) {
            const Source at{body.at.file, use.line};
            const auto start = expressionStart(body, at, source.line(at));
            const Span site{at, start + use.offset, use.length};
            operand(*this, body, use.slot, site);

            const auto& node = body.nodes[use.slot];
            if (node.kind == Kind::call) {
                // An unresolved bare word can still turn out to be an atom.
                if (!node.inputs.empty() || functions.count(node.text)) callSite(site);
            } else if (use.indirectCall) {
                // Keep the owner and any @ marker in their usual colors.
                const auto length = node.text.size();
                if (length <= site.length) callSite({at, site.start + site.length - length, length});
            }
        }
    }
}

} // namespace strix::editor
