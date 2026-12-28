// Give a typed inline record the same qualified identity, ancestry and
// source locations as a standalone definition referenced by its owner.
#include "frontend/source/records.hpp"
#include "frontend/source/input.hpp"

namespace strix {

void Records::begin(std::size_t column) {
    current = source.size() - 1;
    header = column;
    enclosing.clear();
}

void Records::enter(Members& members, std::size_t indent, Declaration record) {
    if (enclosing.size() >= 64) record.at.fail("record nesting exceeds 64 levels", "EvaluationLimit");

    enclosing.push_back({current, indent, members});
    current = source.size();
    source.push_back(std::move(record));
    members = {};
    members.indent = indent;
}

static bool typed(const Binding& field) {
    return identifier(field.key) && field.value.find('^') == 0 && symbol(field.value.substr(1));
}

bool Records::child(Members& members, const Source& at, const std::string& text, std::size_t column) {
    while (!enclosing.empty() && column <= enclosing.back().indent) {
        current = enclosing.back().owner;
        members = enclosing.back().members;
        enclosing.pop_back();
    }

    auto& item = owner();
    if (item.openingBindings || item.instance || item.anonymous() || !item.result.empty()) return false;
    if (column <= members.indent || item.bindings.empty() || !bindingInput(text)) return false;
    if (text.find_first_of("-%@^;") == 0) return false;

    auto& field = item.bindings.back();
    const auto path = item.name + "." + field.key;
    if (members.block) {
        const auto row = readBinding(at, text);
        if (!typed(row)) return false;

        const auto name = path + "." + row.key;
        field.entries.push_back({at, {}, "@" + name, {}});
        field.entries.back().inlineRecord = true;
        enter(members, column, {at, false, name, row.value.substr(1), {}});
        owner().rowKey = row.key;
        return true;
    }

    if (field.ordered || field.live || !field.arrow.empty() || !typed(field)) return false;

    // Flat clauses may start at or before the declaration's column. A
    // following sibling cannot turn such a type requirement into a record.
    if (enclosing.empty() && members.indent <= header) return false;

    const auto parent = field.value.substr(1);
    field.value = "@" + path;
    field.inlineRecord = true;
    enter(members, members.indent, {field.at, false, path, parent, {}});
    return false;
}

void Records::bind(Members& members, const Source& at, const std::string& text, std::size_t column) {
    auto& item = owner();
    const bool function = !item.result.empty();
    auto field = readBinding(at, text, function);

    if (!function && !item.instance && field.key.size() > 1 && field.key.front() == ';' &&
        (field.key[1] == ' ' || field.key[1] == '\t')) {
        const auto start = field.key.find_first_not_of(" \t", 1);
        if (start == std::string::npos) at.fail("expected a live field");
        field.live = true;
        field.key.erase(0, start);
    }

    // Only table rows use a type or reference as the key.
    if (!function && (field.key.front() == '^' || field.key.front() == '@')) {
        if (item.bindings.empty() || item.bindings.back().ordered || !item.bindings.back().value.empty()) {
            at.fail("expected a containing field");
        }
        item.bindings.back().entries.push_back(std::move(field));
    } else {
        members.append(item, std::move(field), column);
    }
}

} // namespace strix
