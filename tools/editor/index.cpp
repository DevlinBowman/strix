// Locate declaration headers, state outputs and structural references.
// Keep a second pass so forward references can cross source files.
#include "index.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"
#include "language/universe/universe.hpp"

namespace strix::editor {

void Index::declare(const Document& items) {
    for (const auto& item : items) {
        if (item.openingBindings) continue;
        if (item.name == "_") continue;
        names.emplace(subject(item), source.key(item.at, item.name));
    }
}

void Index::outputs() {
    const auto& book = *rules;
    for (const auto& [owner, group] : book.branches) {
        for (const auto& entry : book.declaration(owner).bindings) {
            if (!group.peers() && entry.key != "else") continue;

            const auto& name = group.peers() ? entry.key : entry.value;
            const auto* symbol = book.symbols.find(name);
            if (!symbol || symbol->declaredBy != owner) continue;

            const auto start = group.peers() ? source.line(entry.at).find(name) : source.line(entry.at).rfind(name);
            names.emplace(name, Span{entry.at, start, name.size()});
        }
    }
}

void Index::reference(const Span& site, const std::string& name) const {
    const auto target = names.find(name);
    if (target != names.end()) {
        link(site, target->second);
    }
}

void Index::field(const Span& site, const std::string& base, const std::string& name, bool live) const {
    if (!rules) return;

    const auto& catalog = rules->catalog;
    const auto model = catalog.definitions().find(base);
    if (model == catalog.definitions().end()) return;

    const auto& schema = model->second.schema;
    const auto field = schema.find(name);
    if (field != schema.end()) {
        const auto target = source.key(field->second.at, name);
        if (site.at.file != target.at.file || site.at.line != target.at.line) link(site, target);
    } else if (catalog.read(base, name, {}, live).derived) {
        reference(site, name);
    }
}

static void values(const Index& index, const Binding& entry, bool data) {
    const auto& row = index.source.line(entry.at);
    if (entry.key.find_first_of("^@") == 0) {
        index.reference(index.source.key(entry.at, entry.key), entry.key.substr(1));
    }

    auto start = row.rfind(entry.value);
    for (const auto& name : conceptReferences(entry.value)) {
        start = row.find('^', start);
        index.reference({entry.at, start, name.size() + 1}, name);
        start += name.size() + 1;
    }
    if (data && !entry.value.empty() && entry.value.front() == '@' && symbol(entry.value.substr(1))) {
        const auto name = entry.value.substr(1);
        if (start == std::string::npos) start = row.rfind(name);
        if (start != std::string::npos) {
            const auto target = entry.arrow.empty() && !entry.live ? name : "; " + name;
            index.reference({entry.at, start, row[start] == '@' ? entry.value.size() : name.size()}, target);
        }
    }

    for (const auto& child : entry.entries) values(index, child, data);
}

// Opening requests run only in a live World. Resolve their known functions
// without evaluating the request or treating a binding key as an operand.
static void opening(const Index& index, const Binding& entry) {
    const auto scan = [&](const Source& at, const std::string& text, std::size_t start) {
        std::vector<std::size_t> offsets;
        const auto words = expression::tokens(text, at, &offsets);
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (i && words[i - 1] == "?has") continue;

            const auto& word = words[i];
            const Span site{at, start + offsets[i], word.size()};
            if (library::qualified(word)) {
                index.reference(site, library::canonical(word));
            } else if (index.rules && index.rules->functions.count(word)) {
                index.reference(site, word);
                callSite(site);
            }
        }
    };

    const auto& line = index.source.line(entry.at);
    if (library::output(entry.key)) return scan(entry.at, line, 0);

    const auto start = line.find_first_not_of(" \t", line.find(':') + 1);
    if (!entry.ordered) {
        if (start != std::string::npos) scan(entry.at, line.substr(start), start);
        return;
    }

    for (const auto& row : entry.entries) {
        const auto base = row.at.line == entry.at.line ? start : index.source.line(row.at).find_first_not_of(" \t");
        scan(row.at, row.original.empty() ? row.value : row.original, base + row.at.valueColumn);
    }
}

void Index::bindings(const Document& items, const strata::Universe* universe) const {
    for (const auto& item : items) {
        if (item.openingBindings) {
            for (const auto& entry : item.bindings) opening(*this, entry);
            continue;
        }
        const auto& row = source.line(item.at);
        const auto start = row.find('^');
        if (!item.question.empty()) {
            reference({item.at, row.find('?'), 1}, item.parent);
            const auto& selector = item.bindings.front();
            reference({selector.at, selector.at.valueColumn, selector.value.size()}, selector.value.substr(1));
        } else if (start != std::string::npos) {
            const auto name = item.parent.empty() ? item.result.substr(item.result.find('^') + 1) : item.parent;
            reference({item.at, start, name.size() + 1}, name);
        }

        const auto owner = subject(item);
        const auto role = rules && !item.instance && rules->roles().count(item.parent)
            ? &rules->role(owner) : nullptr;
        const auto model = item.instance ? item.parent : item.name;
        const bool data = item.result.empty() && !role;

        for (auto i = item.headerBindings(); i < item.bindings.size(); ++i) {
            const auto& entry = item.bindings[i];

            // Expression operands already have exact locations and lexical resolution.
            const bool expression = role && entry.key != role->subject &&
                (rules->peerGroup(owner) || entry.key == role->expression);
            if (!expression) values(*this, entry, data);

            const auto site = source.key(entry.at, entry.key);
            if (role && universe) {
                const auto& schema = universe->role(item.parent).schema;
                const auto field = schema.find(entry.key);
                if (field != schema.end()) link(site, source.key(field->second.at, entry.key));
            } else if (data) {
                field(site, model, entry.key, false);
            }
        }
    }
}

void Index::issues(const Symbols& symbols) const {
    for (const auto& [name, entry] : symbols.all()) {
        if (!entry.defined()) {
            for (const auto& use : entry.users) {
                const auto& row = source.line(use.at);
                const auto token = use.call ? name : use.token;
                const auto start = row.find(token);
                const Span site = start == std::string::npos ? Span{use.at} : Span{use.at, start, token.size()};
                diagnostic(site, "Undefined " + name);
            }
        }

        if (entry.issue) diagnostic({entry.issue->origin.at}, entry.issue->detail);
    }
}

} // namespace strix::editor
