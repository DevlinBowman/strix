// Split peer entries before interpreting them as ordered values, metadata or tags.
#include "frontend/source/members.hpp"
#include "frontend/source/input.hpp"
#include "frontend/relations/syntax.hpp"
#include "frontend/source/strings.hpp"

#include <cctype>

namespace strix {
namespace {

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

std::string inlineValue(const Source& at, const std::string& text) {
    if (text.empty() || text.front() != '\'') return text;
    return quoteText(readText(text, at));
}

Annotation annotation(const Source& at, char mark, const std::string& entry) {
    const auto colon = entry.find(':');
    const auto key = trim(entry.substr(0, colon));
    if (!identifier(key)) at.fail("expected an annotation name");

    const auto value = colon == std::string::npos ? "" : trim(entry.substr(colon + 1));
    if (value.empty() && (mark == '-' || colon != std::string::npos)) {
        at.fail("expected an annotation value");
    }
    return {at, mark, key, inlineValue(at, value)};
}

struct Entry {
    std::size_t column;
    std::string text;
};

std::vector<Entry> entries(const Source& at, const std::string& text, char mark) {
    const std::string kind = mark == '+' ? "ordered" : mark == '=' ? "mutation" : "annotation";
    std::vector<Entry> result;
    std::size_t start = 0;
    char quote = 0;
    std::size_t depth = 0;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        if (quote) {
            if (i == text.size()) at.fail("unclosed " + kind + " string");
            if (text[i] == '\\' && i + 1 < text.size()) ++i;
            else if (text[i] == quote) quote = 0;
            continue;
        }
        if (i < text.size() && (mark == '+' || mark == '=')) {
            if (text[i] == '(') ++depth;
            if (text[i] == ')' && depth) --depth;
        }
        if (i < text.size() && (text[i] != '|' || depth)) {
            if (text[i] == '"') quote = '"';
            if (text[i] == '\'' && (i == start || std::string(" \t:.").find(text[i - 1]) != std::string::npos)) {
                quote = '\'';
            }
            continue;
        }

        const auto value = trim(text.substr(start, i - start));
        if (value.empty()) at.fail("empty " + kind + " item");

        result.push_back({text.find_first_not_of(" \t", start), value});
        start = i + 1;
    }
    return result;
}

void rows(Binding& field, const Source& at, const std::string& text, bool data, unsigned depth = 1) {
    if (depth > 64) at.fail("collection nesting exceeds 64 levels", "EvaluationLimit");

    for (const auto& [column, value] : entries(at, text, '+')) {
        const Source site{at.file, at.line, column};
        Binding row{site, {}, inlineValue(at, value), {}};
        if (data && value.find("+(") == 0 && value.back() == ')') {
            row.ordered = true;
            row.original = value;
            row.value.clear();

            const auto inner = trim(value.substr(2, value.size() - 3));
            if (!inner.empty()) rows(row, at, inner, true, depth + 1);
        }
        field.entries.push_back(std::move(row));
    }
}

} // namespace

// Keep offsets relative to the start of this line's expression for editor references.
static void expressions(Binding& field, const Source& at, const std::string& text) {
    for (const auto& [column, value] : entries(at, text, '=')) {
        const Source site{at.file, at.line, column};
        field.entries.push_back({site, {}, value, {}});
    }
}

void mutationRows(Binding& clause) {
    if (clause.value.empty()) {
        if (clause.entries.empty()) clause.at.fail("expected at least one mutation in " + clause.key);
        for (const auto& row : clause.entries) {
            if (!row.key.empty()) row.at.fail("expected a mutation in " + clause.key);
        }
        return;
    }

    if (clause.value.find('|') == std::string::npos) return;
    expressions(clause, clause.at, clause.value);
    if (clause.entries.size() == 1) {
        clause.entries.clear();
        return;
    }

    if (!clause.original.empty()) {
        const auto originals = entries(clause.at, clause.original, '=');
        for (std::size_t i = 0; i < clause.entries.size(); ++i) {
            clause.entries[i].original = originals.at(i).text;
        }
        clause.original.clear();
    }
    clause.value.clear();
}

bool Members::child(Declaration& item, const Source& at, const std::string& line, std::size_t column) {
    const bool nested = !item.bindings.empty() && column > indent;
    const bool metadata = line.front() == '-' && line.find_first_of(" \t", 1) == 1;
    if (line.front() == '-' && !metadata && line.find("->") != 0 &&
        (line.size() == 1 || !std::isdigit(static_cast<unsigned char>(line[1])))) {
        at.fail("expected a space after - before the metadata name");
    }

    if (line.front() == '%' || metadata) {
        if (item.openingBindings && !nested) at.fail("expected an annotation owner");
        auto& notes = nested ? item.bindings.back().annotations : item.annotations;
        const auto mark = line.front();
        for (const auto& entry : entries(at, line.substr(1), mark)) {
            notes.push_back(annotation(at, mark, entry.text));
        }
        return true;
    }

    // A bare expression following an empty clause is a row. The Universe
    // decides which clauses accept it. Named bindings still end the block.
    if (!block && !item.bindings.empty() && !item.instance && !item.parent.empty()) {
        auto& field = item.bindings.back();
        if (field.value.empty() && !field.ordered && !bindingInput(line) && !externalBinding(line)) {
            expressions(field, at, line);
            return true;
        }
    }

    if (!nested || !block) return false;
    rows(item.bindings.back(), at, line, !item.openingBindings && item.result.empty());
    return true;
}

void Members::append(Declaration& item, Binding field, std::size_t column) {
    indent = column;
    block = false;
    if (field.key.front() == '+') {
        field.ordered = true;
        field.key = trim(field.key.substr(1));
        if (!identifier(field.key)) field.at.fail("expected an ordered field name");

        block = field.value.empty();
        const bool open = !item.result.empty() && field.value == "_";
        if (!block && !open && !(field.value.front() == '^' && symbol(field.value.substr(1)))) {
            rows(field, field.at, field.value, !item.openingBindings && item.result.empty());
            field.value.clear();
        }
    }
    item.bindings.push_back(std::move(field));
}

} // namespace strix
