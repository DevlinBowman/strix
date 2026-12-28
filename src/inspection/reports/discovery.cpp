// Explain a symbol using the same requirements and use sites that gate play.
// Keep each direct use and show one shortest path from each enclosing declaration.
#include "inspection/reports/inspect.hpp"
#include "inspection/catalog.hpp"
#include "standard/library.hpp"

#include <ostream>

namespace strix {

void expectation(std::ostream& out, const Expectation& use, const std::string& model) {
    out << "        ";
    if (!model.empty()) out << model << ".";
    out << (model.empty() && !use.reference.empty() ? use.reference : use.field);
    if (use.field != "->") out << " :";
    out << " " << library::annotation(use.type);
    if (use.evidence == Evidence::missing) out << " [missing]";
    if (use.evidence == Evidence::incompatible) out << " [incompatible]";
    if (use.evidence == Evidence::satisfied) out << " [satisfied]";

    out << "    # ";
    if (use.owner.front() == ':') out << use.site;
    else out << use.owner << (use.site == "->" ? " ->" : "." + use.site);
    if (!model.empty() && !use.reference.empty()) out << "  " << use.reference;
    out << " " << use.at.location() << '\n';
}

static std::string operand(const Use& use, const Declarations& declarations) {
    // Keep the entire condition. Printing only the referenced token would
    // turn "not ^Alive" into a claim that the subject must be alive.
    const auto owner = declarations.find(use.owner);
    if (owner != declarations.end() && use.token.front() == '^') {
        for (const auto& field : owner->second.bindings) {
            if (field.key == use.site && field.at.line == use.at.line) return field.value;
        }
    }
    return use.call ? use.token.substr(1) : use.token;
}

static void references(std::ostream& out, const Symbol& entry, const Declarations& declarations) {
    bool started = false;
    for (const auto& use : entry.users) {
        // A named result is already visible in its own source declaration.
        if (use.shared || (use.site == "else" && !declarations.count(use.owner))) continue;
        if (!started) out << "    Referenced by\n";
        started = true;

        const auto owner = declarations.find(use.owner);
        const bool anonymous = owner != declarations.end() && owner->second.anonymous();
        out << "        ";
        if (anonymous) out << (use.site.empty() ? ":: _" : declarationHead(owner->second));
        else out << use.owner;
        if (!use.site.empty()) {
            out << "\n            " << use.site;
            if (use.site != "->") out << " :";
        }
        out << " " << operand(use, declarations) << "    # " << use.at.location() << '\n';
    }
}

static void paths(std::ostream& out, const Symbols& symbols, const std::string& target,
                  const Declarations& declarations, const Symbols* consumer) {
    bool started = false;
    for (const auto& path : symbols.traces(target, consumer)) {
        if (path.size() < 2) continue;

        if (!started) out << "    Dependencies\n";
        started = true;
        std::string indent(8, ' ');
        out << indent << path.front().owner << '\n';
        for (const auto& use : path) {
            if (use.shared) continue;
            if (!use.site.empty()) {
                indent += "    ";
                out << indent << use.site << '\n';
            }

            indent += "    ";
            const auto from = operand(use, declarations);
            const bool showSource = use.property || from.find('|') != std::string::npos;
            out << indent << (showSource ? from : use.token.substr(1));
            if (&use == &path.back() && !symbols.find(target)->defined()) out << " [undefined]";
            out << '\n';
        }
    }
}

void describe(std::ostream& out, const Symbols& symbols, const std::string& name,
              const Declarations& declarations, const Symbols* consumer, References scope) {
    const auto* entry = symbols.find(name);
    if (!entry) throw std::runtime_error("unknown definition " + name);

    const auto reason = symbols.problem(name);
    if (entry->declared && entry->users.empty() && entry->expected.empty() && reason.empty()) return;

    out << name << "\n    Status       " << inspection::status(*entry) << '\n';
    if (entry->defined() && !reason.empty()) out << "    " << reason << '\n';

    if (const auto finding = symbols.diagnostic(name)) out << describe(*finding) << '\n';

    if (!entry->expected.empty()) out << "    Expected\n";
    for (const auto& use : entry->expected) expectation(out, use);
    references(out, *entry, declarations);
    if (scope == References::direct) return;
    if (entry->universe.empty() || entry->supplied || consumer) paths(out, symbols, name, declarations, consumer);
}

void issues(std::ostream& out, const World& world) {
    const auto links = inspection::index(world, inspection::Section::issues);
    if (links.empty()) {
        out << "No unresolved references or requirements.\n";
        return;
    }

    out << "Incomplete\n";
    for (const auto& link : links) {
        const auto& name = link.target.name;
        if (link.target.kind == inspection::Kind::opening) {
            out << "    ; " << name << " [pending]\n";
        } else {
            const auto* item = inspection::declaration(world, link.target);
            const bool anonymous = item && item->anonymous() && name == subject(*item);
            const auto& symbols = world.rules().symbols;
            out << (anonymous ? "    " : "    @") << symbols.problem(name) << '\n';
            if (!symbols.find(name)->blockedBy) {
                if (const auto finding = symbols.diagnostic(name)) out << describe(*finding) << '\n';
            }
        }
    }
}

} // namespace strix
