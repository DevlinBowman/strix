// Reuse Strix Boolean expressions over inspection facts. Only mixed questions project tags onto live IDs.
#include "compiler/expressions/functions.hpp"
#include "inspection/annotations.hpp"
#include "frontend/expressions/parse.hpp"

namespace strix::inspection {
namespace {

using Tags = std::set<std::string>;
using Index = std::map<std::string, Tags>;

struct Query {
    Source at{"<tags>"};
    Symbols symbols;
    Functions functions;
    std::vector<std::string> terms;
    bool live = false;

    Query(const World& world, const std::string& text) {
        const auto tokens = expression::tokens(text, at);
        Declaration item{at, false, "Tagged", {}, {}, "^Boolean"};
        std::string body;
        for (std::size_t i = 0; i < tokens.size(); ++i) {
            const auto& token = tokens[i];
            if (token == "(" || token == ")" || token == "and" || token == "or" || token == "not") {
                body += " " + token;
                continue;
            }

            if (token == "%" && i + 1 < tokens.size() && identifier(tokens[i + 1])) {
                terms.push_back("%" + tokens[++i]);
            } else if (token.front() == '^' && symbol(token.substr(1))) {
                world.rules().selection(token.substr(1));
                terms.push_back(token);
                live = true;
            } else {
                at.fail("expected a tag or selector, got " + token);
            }

            const auto key = "term" + std::to_string(terms.size());
            item.bindings.push_back({at, key, "^Boolean", {}});
            body += " " + key;
        }

        item.bindings.push_back({at, "->", body, {}});
        symbols.observe(item, ExternalBindings::expressions);
        functions = readFunctions({{item.name, item}}, symbols);
        linkFunctions(functions, world.rules().catalog, symbols);
    }

    bool matches(const World& world, const std::string& path, const Tags& tags) const {
        std::vector<Scalar> values;
        for (const auto& term : terms) {
            if (term.front() == '%') values.push_back(tags.count(term.substr(1)) != 0);
            else values.push_back(world.matches(term.substr(1), {path}));
        }
        const Evaluation view{functions, world.rules().catalog, symbols};
        return std::get<bool>(view.call("Tagged", values));
    }
};

} // namespace

TagPredicate tagPredicate(const World& world, const std::string& text) {
    Query query(world, text);
    auto& body = query.functions.at("Tagged");
    for (std::size_t i = 0; i < query.terms.size(); ++i) {
        body.nodes.at(body.parameters.at(i).slot).text = query.terms[i];
    }
    return {std::move(body), query.live};
}

bool tagExpression(const std::vector<std::string>& words) {
    for (std::size_t i = 0; i < words.size(); ++i) {
        if (words[i] != "%") continue;
        if (!i || words[i - 1] == "(" || words[i - 1] == "not" ||
            words[i - 1] == "and" || words[i - 1] == "or") return true;
    }
    return false;
}

std::vector<std::string> tagged(const World& world, const std::string& expression) {
    const Query query(world, expression);
    Index index;
    for (const auto& [path, note] : annotations(world)) {
        if (note.mark == '%') index[path].insert(note.key);
    }

    std::vector<std::string> result;
    if (!query.live) {
        for (const auto& [path, tags] : index) {
            if (query.matches(world, path, tags)) result.push_back(path);
        }
        return result;
    }

    for (const auto& [id, instance] : world.instances()) {
        auto tags = index[id.name];
        auto type = instance.definition;
        while (!type.empty()) {
            const auto& inherited = index[type];
            tags.insert(inherited.begin(), inherited.end());
            type = world.rules().catalog.definition(type).parent;
        }
        if (query.matches(world, id.name, tags)) result.push_back(id.name);
    }
    return result;
}

} // namespace strix::inspection
