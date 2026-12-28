// A request can refine a population with Boolean expressions before asking
// for a result. Parentheses let @ capture the entire request at once.
#include "frontend/requests.hpp"
#include "frontend/relations/syntax.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"
#include "language/values.hpp"

namespace strix {

// Keep the selector as a prerequisite so discovery and failed eligibility
// follow the same chain as an explicit Filter with is and where bindings.
Declaration namedFilter(const Source& at, const std::string& name,
                        const std::string& question, std::size_t column) {
    std::vector<std::size_t> offsets;
    const auto words = expression::tokens(question, at, &offsets);
    if (words.empty() || words.front().front() != '^' || !symbol(words.front().substr(1))) {
        at.fail("expected ^Selector after ?");
    }

    Declaration item{at, false, name, "Filter", {}};
    item.question = question;
    item.bindings.push_back({{at.file, at.line, column}, "is", words.front(), {}});
    if (words.size() == 1) {
        item.bindings.push_back({at, "where", "true", {}});
        return item;
    }

    if (words[1] != "and" || words.size() == 2) at.fail("expected and followed by a predicate");
    int depth = 0;
    for (std::size_t i = 2; i < words.size(); ++i) {
        if (words[i] == "(") ++depth;
        if (words[i] == ")") --depth;
        if (words[i] == "or" && depth == 0) {
            at.fail("group alternatives after the selector as ^Selector and (a or b)");
        }
    }

    const Source predicate{at.file, at.line, column + offsets[2]};
    item.bindings.push_back({predicate, "where", question.substr(offsets[2]), {}});
    return item;
}

static void projection(Request& result, const std::vector<std::string>& words,
                       std::size_t pos, std::size_t end, const Source& at) {
    if (pos == end) return;
    if (words[pos].front() != '?' || !identifier(words[pos].substr(1))) at.fail("expected ?result");

    result.projection = words[pos++].substr(1);
    if (result.projection == "lowest" || result.projection == "has") {
        if (pos == end || !identifier(words[pos])) at.fail("expected a field after ?" + result.projection);
        result.argument = words[pos++];
    }
    if (pos != end) at.fail("unexpected input after ?" + result.projection);
}

// A named question starts with an existing selection. An inline condition
// starts with every live subject and participates in the same predicate chain.
static void questionSource(Request& result, const std::string& source, const Source& at) {
    result.path = source.empty() ? "?" : "? " + source;
    result.question = relationBinding(at, source);
    if (result.question) return;

    // A positional selection such as saved.1 is an operand, not a
    // selector name. Preserve _.field as a predicate on the current member.
    const bool addressed = source.find('@') == 0;
    const auto operand = addressed ? source.substr(1) : source;
    const auto dot = operand.find('.');
    const auto root = operand.substr(0, dot);
    const bool indexed = dot != std::string::npos && dot + 1 < operand.size() &&
                         operand.find_first_not_of("0123456789.-", dot + 1) == std::string::npos;
    const bool local = identifier(root) && root != "_" && (indexed || (addressed && dot == std::string::npos));
    if (source.find('[') == 0 || local) {
        result.computation = Binding{at, "->", result.path, {}};
        return;
    }

    const auto name = source.find('^') == 0 ? source.substr(1) : source;
    if (symbol(name) && name != "true" && name != "false") {
        result.selector = name;
        return;
    }

    result.selector = "_";
    if (!source.empty()) result.predicates.push_back({at, "?", source, {}});
}

// A range or question inside an address belongs to its expression, not the outer request.
static std::size_t stageEnd(const std::vector<std::string>& words, std::size_t pos, std::size_t end) {
    int depth = 0;
    for (; pos < end; ++pos) {
        const auto& token = words[pos];
        const bool nested = token == "?" && pos && (words[pos - 1] == "=>" || words[pos - 1] == ">>");
        const bool suffix = token.front() == '?' && !nested && !expression::applicationQuery(token);
        if (!depth && (token == ">>" || suffix)) break;
        if (token == "(" || token == "[") ++depth;
        if (token == ")" || token == "]") --depth;
    }
    return pos;
}

// Only a complete request needs the host's count projection. Prefix # on
// individual values stays in the expression grammar so arithmetic still composes.
static bool countRequest(const std::vector<std::string>& words) {
    if (words.size() < 2 || words.front() != "#") return false;
    const auto selector = [](const std::string& word) {
        return word.front() == '^' && !library::qualified(word);
    };
    if (words[1] != "(") return selector(words[1]);
    if (words.size() < 4 || words.back() != ")") return false;
    if (words[2] == "?" || selector(words[2])) return true;

    const auto end = words.size() - 1;
    const auto stop = stageEnd(words, 2, end);
    if (stop < end && words[stop] == ">>") return true;

    const auto dots = words[2] == "-" ? 4u : 3u;
    return dots < end && words[dots] == "..";
}

Request request(const std::string& expression, const Source& at) {
    std::vector<std::size_t> offsets;
    auto words = expression::tokens(expression, at, &offsets);
    if (words.empty()) at.fail("expected a subject");

    Request result;
    std::size_t pos = 0;
    auto end = words.size();
    const bool count = countRequest(words);
    if (count) ++pos;

    // Only a standalone address captures a subject. Preserve @ inside compound expressions.
    const bool address = stageEnd(words, pos, end) == pos + 1;
    if ((address || words[pos] == "@") && words[pos].front() == '@') {
        result.capture = true;
        result.addressed = words[pos] != "@";
        words[pos].erase(0, 1);
        ++offsets[pos];
        if (words[pos].empty()) ++pos;
    }

    if ((result.capture || count) && pos < end && words[pos] == "(") {
        if (words.back() != ")") at.fail("expected ) after subject");
        ++pos;
        --end;
    }
    if (pos >= end) at.fail("expected a subject");

    const bool question = words[pos] == "?";
    if (question) ++pos;
    const auto start = pos;
    pos = stageEnd(words, pos, end);
    std::string source;
    if (pos != start) {
        const auto stop = offsets[pos - 1] + words[pos - 1].size();
        source = expression.substr(offsets[start], stop - offsets[start]);
    } else if (!question) {
        at.fail("expected a subject");
    }

    const bool negative = start < end && words[start] == "-";
    const auto dots = start + (negative ? 2 : 1);
    if (!question && dots < pos && words[dots] == "..") result.range = readRange(source, at);
    result.path = source;
    if (question) {
        questionSource(result, source, at);
    } else if (!result.range) {
        const bool single = pos == start + 1;
        if (single && source.front() == '^' && !library::qualified(source)) {
            result.selector = source.substr(1);
            if (!symbol(result.selector)) at.fail("invalid subject " + source);
        } else if (!single || !addressPath(source) || source == "true" || source == "false" ||
                   (!result.addressed && library::qualified(source))) {
            // Anything outside the subject grammar belongs to the expression parser.
            result.computation = Binding{at, "->", source, {}};
        }
    }

    while (pos < end && words[pos] == ">>") {
        const auto start = ++pos;
        pos = stageEnd(words, pos, end);
        if (start == pos) at.fail("expected a predicate after >>");

        const auto last = offsets[pos - 1] + words[pos - 1].size();
        const auto predicate = expression.substr(offsets[start], last - offsets[start]);
        result.predicates.push_back({at, ">>", predicate, {}});
    }
    projection(result, words, pos, end, at);
    if (count) {
        if (!result.projection.empty()) at.fail("expected one result for #");
        result.projection = "count";
    }
    return result;
}

} // namespace strix
