// Format field values and definition reports for the terminal.
#include "inspection/reports/inspect.hpp"
#include "language/universe/universe.hpp"
#include "frontend/source/strings.hpp"

#include <algorithm>
#include <ostream>
#include <sstream>

namespace strix {

static void orderedItems(std::ostream& out, const Ordered& items);

struct Print {
    std::ostream& out;
    void operator()(const Nested& nested) const {
        out << "+(";
        orderedItems(out, nested.data->items);
        out << ")";
    }
    void operator()(Number number) const { out << number; }
    void operator()(bool flag) const { out << (flag ? "true" : "false"); }
    void operator()(const std::string& text) const { out << quoteText(text); }
    void operator()(const Atom& atom) const { out << atom.text; }
    void operator()(const Application& request) const { out << spelling(request); }
    void operator()(const RecordedAction& event) const { out << spelling(event); }
    void operator()(const InstanceId& id) const { out << "; " << id.name; }
    void operator()(const Reference& ref) const { out << (ref.selected ? '^' : '@') << ref.name; }
};

void printScalar(std::ostream& out, const Scalar& value) {
    std::visit(Print{out}, value);
}

void printResult(std::ostream& out, const Scalar& result) {
    out << "-> ";
    printScalar(out, result);
    out << '\n';
}

static void orderedItems(std::ostream& out, const Ordered& items) {
    bool first = true;
    for (const auto& item : items) {
        if (!first) out << " | ";
        if (const auto* id = std::get_if<InstanceId>(&item)) out << "@" << id->name;
        else printScalar(out, item);
        first = false;
    }
}

static void writeValue(std::ostream& out, const Value& value, const SourceLayout& layout) {
    if (const auto* items = std::get_if<Ordered>(&value)) {
        orderedItems(out, *items);
        out << '\n';
        return;
    }
    if (const auto* scalar = std::get_if<Scalar>(&value)) {
        printScalar(out, *scalar);
    } else if (const auto* items = std::get_if<NumberList>(&value)) {
        out << "[" << items->size() << "]";
        for (const auto number : *items) out << " " << number;
    } else if (const auto* ids = std::get_if<InstanceList>(&value)) {
        out << "[" << ids->size() << "]";
        for (const auto& id : *ids) out << " " << id.name;
    } else if (const auto* rows = std::get_if<Facts>(&value)) {
        out << "[" << rows->size() << "]\n";
        printFacts(out, *rows);
        return;
    } else {
        for (const auto& [ref, entry] : std::get<Table>(value)) {
            if (layout.field) layout.field({});
            out << '\n' << layout.indent << "        @" << ref.name << " : ";
            printScalar(out, entry);
        }
    }
    out << '\n';
}

void printOutput(std::ostream& out, const Value& value, bool newline) {
    const auto* scalar = std::get_if<Scalar>(&value);
    const auto* text = scalar ? std::get_if<std::string>(scalar) : nullptr;
    if (!text) {
        if (newline) return writeValue(out, value, {});
        if (scalar) return printScalar(out, *scalar);

        std::ostringstream rendered;
        writeValue(rendered, value, {});
        auto content = rendered.str();
        if (!content.empty() && content.back() == '\n') content.pop_back();
        out << content;
        return;
    }

    for (const unsigned char ch : *text) {
        if (ch == '\n' || ch == '\t' || (ch >= 32 && ch != 127)) out << ch;
        else {
            const auto quoted = quoteText(std::string(1, ch));
            out << quoted.substr(1, quoted.size() - 2);
        }
    }
    if (newline) out << '\n';
}

void printField(std::ostream& out, const std::string& key, const Value& value,
                bool changed, const SourceLayout& layout, const Binding* rows) {
    if (layout.field) layout.field(key);
    out << layout.indent << (changed ? "  * " : "    ");
    if (std::holds_alternative<Ordered>(value)) out << "+ ";
    out << key << " :";
    if (rows) return sourceRows(out, *rows, layout);

    const auto* items = std::get_if<Ordered>(&value);
    if (!std::holds_alternative<Table>(value) && (!items || !items->empty())) out << ' ';
    writeValue(out, value, layout);
}

std::string liveContext(const Rulebook& rules, const inspection::Links& links) {
    std::ostringstream out;
    bool actions = false;
    for (const auto& link : links) {
        if (!link.check) continue;
        if (!actions && rules.performs(link.check->rule, strata::Effect::update)) {
            if (out.tellp() > 0) out << '\n';
            actions = true;
        }

        out << "    " << link.token << '\n';
    }
    return out.str();
}

void inspectOpening(std::ostream& out, const Declaration& request) {
    out << "# " << request.at.location() << '\n';
    source(out, request);
}

static void declaration(std::ostream& out, const Declaration& item, const Declarations& definitions,
                        const Functions& functions,
                        const Rulebook* rules = nullptr) {
    out << "# " << item.at.location() << '\n';
    source(out, item, {{}, {}, &definitions});
    if (!item.result.empty()) signature(out, functions.at(item.name), item.result == "_", rules);
}

void inspect(std::ostream& out, const Rulebook& rules, const std::string& name) {
    const auto found = rules.declarations.find(rules.symbols.origin(name));
    if (found != rules.declarations.end()) {
        declaration(out, found->second, rules.declarations, rules.functions, &rules);
        if (rules.hasClause(name) && rules.symbols.find(name)->ready()) {
            requirements(out, rules, name);
        }
    } else {
        const auto* entry = rules.symbols.find(name);
        if ((entry && entry->supplied) || (!entry && rules.universe->module().symbols.find(name))) {
            inspectUniverse(out, rules, name);
            return;
        }
    }

    describe(out, rules.symbols, name, rules.declarations);
}

void inspectUniverse(std::ostream& out, const Rulebook& rules, const std::string& name) {
    const auto& module = rules.universe->module();
    const auto source = module.definitions.find(name);
    if (source != module.definitions.end()) declaration(out, source->second, module.definitions, module.functions);
    if (!rules.roles().count(name)) {
        describe(out, module.symbols, name, module.definitions, &rules.symbols);
        return;
    }

    std::vector<const Declaration*> helpers;
    const auto& values = rules.universe->role(name).values;
    for (const auto& [key, value] : values) {
        const auto& helper = rules.universe->policy(name, key);
        helpers.push_back(&module.definitions.at(helper.name));
    }

    std::stable_sort(helpers.begin(), helpers.end(), [](const auto* a, const auto* b) {
        return a->at.line < b->at.line;
    });
    for (const auto* helper : helpers) declaration(out, *helper, module.definitions, module.functions);
    describe(out, rules.symbols, name, rules.declarations);
}

} // namespace strix
