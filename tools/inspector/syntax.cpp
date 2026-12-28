// Color Strix tokens in place. The rulebook identifies names and contracts,
// including universe-specific spellings. Quoted data and comments stay opaque.
#include "inspector/view.hpp"
#include "standard/library.hpp"
#include "language/universe/universe.hpp"

#include <cctype>

namespace strix::browser {
namespace {

bool word(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '.';
}

Tone identity(const Rulebook& rules, bool supplied, const std::string& name, Tone fallback) {
    const auto* scope = supplied ? &rules.universe->module() : nullptr;
    const auto& definitions = scope ? scope->definitions : rules.declarations;
    const auto& functions = scope ? scope->functions : rules.functions;
    const auto& symbols = scope ? scope->symbols : rules.symbols;

    const auto* symbol = symbols.find(name);
    if (symbol && !symbol->defined()) return Tone::error;
    if (functions.count(name)) return Tone::function;

    const auto item = definitions.find(scope ? name : symbols.origin(name));
    const auto& roles = rules.roles();
    const auto role = roles.find(!supplied && item != definitions.end() ? item->second.parent : name);
    if (role != roles.end()) {
        return role->second.effect == strata::Effect::update ? Tone::action : Tone::filter;
    }
    if (item != definitions.end()) return item->second.parent.empty() ? Tone::link : Tone::definition;
    if (symbol && !symbol->universe.empty()) return Tone::link;
    return fallback;
}

Tone identifier(const World& world, bool supplied, std::string_view text,
                std::string_view previous, bool binding) {
    const auto& rules = world.rules();
    if (!binding) {
        const auto token = previous == "^" ? "^" + std::string(text) : std::string(text);
        if (const auto* operation = library::find(token)) return operation->invoke ? Tone::function : Tone::keyword;
    }
    if (previous == ";") return Tone::instance;
    if (!supplied && previous == "@") {
        const auto address = rules.symbols.address(std::string(text), {}, [&](const std::string& name) {
            return world.instances().count({name});
        });
        if (address.kind == Address::Kind::instance) return Tone::instance;
    }

    if (previous == "^" || previous == "@" || previous == "::") {
        return identity(rules, supplied, std::string(text), previous == "^" ? Tone::link : Tone::definition);
    }

    if (text == "_") return Tone::dim;
    if (text == "true" || text == "false") return Tone::boolean;
    if (text == "and" || text == "or" || text == "not") return Tone::operation;
    if (text == "if" || text == "then" || text == "else") return Tone::keyword;

    const std::string name(text);
    if (!supplied && !previous.empty() && rules.hasClause(std::string(previous))) {
        if (world.instances().count({name})) return Tone::instance;
    }
    if (binding) {
        if (!supplied && rules.symbols.origin(name) != name) return Tone::filter;
        for (const auto& [name, role] : rules.roles()) {
            if (text == role.expression || text == role.subject || text == role.result || text == role.guard) {
                return Tone::keyword;
            }
        }
        return Tone::field;
    }

    return identity(rules, supplied, name, Tone::field);
}

std::size_t quoted(std::string_view text) {
    std::size_t end = 1;
    while (end < text.size()) {
        const auto c = text[end++];
        if (c == text.front()) break;
        if (c == '\\' && end < text.size()) ++end;
    }
    return end;
}

} // namespace

void highlight(const World& world, bool supplied, std::string_view line, const Token& token) {
    std::string_view previous;
    while (!line.empty()) {
        const auto pair = line.substr(0, 2);
        const auto first = line.front();
        std::size_t length = 1;
        auto tone = Tone::base;
        if (first == ' ') {
            while (length < line.size() && line[length] == ' ') ++length;
        } else if ((first == '#' && (previous.empty() || pair == "# ")) || pair == "//") {
            token(line, Tone::dim);
            return;
        } else if (first == '"' || first == '\'') {
            length = quoted(line);
            tone = Tone::literal;
        } else if (first == '[' && line.find(']') != std::string_view::npos) {
            length = line.find(']') + 1;
            const auto annotation = line.substr(0, length);
            const auto body = annotation.substr(1, length - 2);
            if (!body.empty() && body.find_first_not_of("0123456789") == std::string_view::npos) {
                tone = Tone::number;
            } else if (annotation == "[satisfied]") tone = Tone::pass;
            else if (annotation == "[true]" || annotation == "[false]") tone = Tone::boolean;
            else if (annotation == "[blocked]" || annotation == "[not evaluated]") tone = Tone::dim;
            else tone = Tone::error;
        } else if (first >= '0' && first <= '9') {
            while (length < line.size() && line[length] >= '0' && line[length] <= '9') ++length;
            tone = Tone::number;
        } else if (first == '*' && previous.empty()) {
            tone = Tone::accent;
        } else if (pair == "::" || pair == "->") {
            length = 2;
            tone = Tone::accent;
        } else if (pair == "..") {
            length = 2;
            tone = Tone::operation;
        } else if (word(first)) {
            while (length < line.size() && word(line[length])) ++length;
            const auto next = line.find_first_not_of(' ', length);
            const bool binding = next != std::string_view::npos && line[next] == ':';
            const auto name = line.substr(0, length);
            const auto tail = line.substr(length);
            tone = identifier(world, supplied, name, previous, binding);
            if ((previous == "^" || previous == "@") && tail == " [failed]") {
                tone = Tone::error;
            }
        } else if (first == '$') {
            tone = Tone::link;
        } else if (previous.empty() && (first == '+' || first == '-' || first == '%')) {
            tone = Tone::accent;
        } else if (first == ';') {
            tone = Tone::instance;
        } else if (first == '^') {
            tone = Tone::link;
        } else if (first == '@') {
            tone = Tone::definition;
        } else if (first == ':') {
            tone = Tone::dim;
        } else {
            tone = Tone::operation;
        }

        const auto piece = line.substr(0, length);
        token(piece, tone);
        if (first != ' ') previous = piece;
        line.remove_prefix(length);
    }
}

} // namespace strix::browser
