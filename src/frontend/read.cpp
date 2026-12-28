// Read the Strix subset of SDOS. Parsing preserves names and values as written,
// leaving type resolution, duplicates and domain roles to the consuming compiler.
#include "frontend/source/output.hpp"
#include "frontend/source/input.hpp"
#include "frontend/source/capture.hpp"
#include "frontend/source/records.hpp"
#include "frontend/requests.hpp"
#include "frontend/relations/syntax.hpp"
#include "frontend/expressions/parse.hpp"

#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace strix {

std::string Source::location() const {
    return line == 0 ? file : file + ":" + std::to_string(line);
}

bool identifier(const std::string& text) {
    static const std::string letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static const std::string allowed = letters + "_0123456789";

    return text.find_first_of(letters) == 0 && text.find_first_not_of(allowed) == std::string::npos;
}

bool symbol(const std::string& text) {
    std::size_t start = 0;
    while (true) {
        const auto dot = text.find('.', start);
        if (!identifier(text.substr(start, dot - start))) return false;
        if (dot == std::string::npos) return true;

        start = dot + 1;
    }
}

Declaration readHeader(const Source& at, const std::string& text, std::size_t indent) {
    std::istringstream input(text);
    std::string marker, name, head, extra;
    if (!(input >> marker >> name >> head)) {
        at.fail("expected :: Type _, :: Name ^Base, :: Name ? ^Selector and predicate, :: Name -> ^Result or ; id ^Definition");
    }

    const bool instance = marker == ";";
    if (!instance && marker != "::") at.fail("expected :: or ;");
    const bool pattern = instance && name.find('{') != std::string::npos;
    if (!symbol(name) && !pattern && !(name == "_" && (instance || head.front() == '^'))) {
        at.fail("invalid identity " + name);
    }

    if (!instance && head == "?") {
        const auto start = text.find_first_not_of(" \t", text.find('?') + 1);
        if (start == std::string::npos) at.fail("expected ^Selector after ?");

        return namedFilter(at, name, text.substr(start), indent + start);
    }

    if (!instance && head == "->") {
        std::string result = "_";
        if (input >> result) {
            if (result == "+") {
                if (!(input >> result) || (result != "_" && (result.front() != '^' || !symbol(result.substr(1))))) {
                    at.fail("expected -> + ^Type");
                }
                result = "+ " + result;
            } else if (result != "_" && (result.front() != '^' || !symbol(result.substr(1)))) {
                at.fail("expected -> ^Type or -> _");
            }
        }
        if (input >> extra) at.fail("unexpected text after result type");
        return {at, false, name, {}, {}, result};
    }

    if (input >> extra) at.fail("unexpected text after declaration");
    if (!instance && head == "_") return {at, false, name, {}, {}};
    if (head.front() != '^' || !symbol(head.substr(1))) {
        at.fail("expected ^Name (use ; id ^Type for a live instance)");
    }

    return {at, instance, name, head.substr(1), {}};
}

// Inspect the separator without resolving any external values in the input.
bool bindingInput(const std::string& text) {
    const auto separator = text.find_first_of(":\"'");
    return separator != std::string::npos && text[separator] == ':';
}

static Input readSource(std::istream& input, const std::string& file, const Providers& providers, bool interactive) {
    Members members;
    Source at{file};
    Document result;
    Records records(result);
    Document contributions;
    bool contributed = false;
    std::string text;

    while (std::getline(input, text)) {
        ++at.line;
        const auto start = text.find_first_not_of(" \t\r");
        if (start == std::string::npos || (!interactive && text[start] == '#')) continue;
        if (text.compare(start, 2, "//") == 0) continue;

        text.erase(0, start);
        text.erase(text.find_last_not_of(" \t\r") + 1);
        const bool instance = text.front() == ';' &&
                              (text.find(':') == std::string::npos || text.find('{') < text.find(':'));
        const bool inspect = interactive && instance;
        if (text.compare(0, 2, "::") == 0 || (instance && !inspect)) {
            contributed = false;
            members = {};
            members.indent = start + 4;
            result.push_back(readHeader(at, text, start));
            records.begin(start);
            continue;
        }

        if (auto statement = outputStatement(text, at)) {
            if (result.empty() || !result.back().openingBindings) {
                result.push_back({at, false, {}, {}, {}, {}, true});
            }

            contributed = false;
            members = {};
            records.begin(start);
            members.append(result.back(), std::move(*statement), start);
            continue;
        }

        if (contributed && start > members.indent && members.child(contributions.back(), at, text, start)) {
            continue;
        }
        contributed = false;
        if (!result.empty() && records.child(members, at, text, start)) continue;
        if (!result.empty() && members.child(records.owner(), at, text, start)) continue;
        const bool table = !result.empty() && !records.owner().bindings.empty() &&
                           !records.owner().bindings.back().ordered && records.owner().bindings.back().value.empty();
        if ((text.front() == '@' || text.front() == '^') && externalBinding(text) &&
            (!table || text.find(':') == std::string::npos)) {
            auto field = readBinding(at, text);
            members = {};
            members.indent = start;
            contributed = true;
            contributions.push_back({at, false, {}, {}, {std::move(field)}, {}, false, true});
            continue;
        }

        // Before the first header, bindings belong to the world. A header
        // starts its own scope regardless of indentation.
        if (result.empty()) {
            if (interactive && !bindingInput(text)) {
                return Binding{{"<input>"}, "->", captureExpression(text, at, providers), {}};
            }
            if (text.front() == '%' || text.front() == '-') at.fail("expected an annotation owner");
            if (text.find(':') == std::string::npos) at.fail("expected a declaration");
            result.push_back({at, false, {}, {}, {}, {}, true});
        }
        auto& item = records.owner();
        // A printed live field can carry an SDOS change marker. Loading
        // its value establishes a new starting point for this instance.
        if (item.instance && text.front() == '*') {
            const auto key = text.find_first_not_of(" \t", 1);
            if (key == std::string::npos) at.fail("expected a field after *");
            text.erase(0, key);
        }

        records.bind(members, at, text, start);
    }

    result.insert(result.end(), contributions.begin(), contributions.end());
    if (input.bad()) at.fail("could not read source");
    for (auto& item : result) {
        if (!item.result.empty()) expression::group(item.bindings);
    }
    capture(result, providers);
    return result;
}

Document read(std::istream& input, const std::string& file, const Providers& providers) {
    return std::get<Document>(readSource(input, file, providers, false));
}

Input readInput(const std::string& text, const Providers& providers) {
    std::istringstream input(text);
    const bool single = text.find_first_not_of(" \t\r\n", text.find('\n')) == std::string::npos;
    return readSource(input, "./<input>", providers, single);
}

Document readFiles(const std::vector<std::string>& files, const Providers& providers) {
    Document result;
    for (const auto& file : files) {
        std::ifstream input(file);
        if (!input) throw std::runtime_error("cannot open " + file);

        auto part = read(input, file, providers);
        result.insert(result.end(), std::make_move_iterator(part.begin()), std::make_move_iterator(part.end()));
    }
    return result;
}

} // namespace strix
