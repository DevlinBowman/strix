// Bind the roots of a question once. Re-read their paths against each live
// view until the author captures the answer through the population pipeline.
#include "runtime/world.hpp"
#include "runtime/subjects/depth.hpp"
#include "interpreter/relations/match.hpp"
#include "frontend/relations/syntax.hpp"
#include "language/values.hpp"

namespace strix {

RelationshipEndpoint World::endpoint(const std::string& token, const Source& at) const {
    if (token.front() == '^') return Scalar{evaluation().selected(token.substr(1), at)};
    if (token.front() == '@') {
        const auto path = token.substr(1);
        const auto root = address(path);
        if (root.kind == Address::Kind::unresolved) at.fail("unknown subject " + token, "Undefined", Phase::runtime);

        const auto subject = identify(root);
        if (subject.fields.empty()) {
            if (const auto* value = std::get_if<Value>(&subject.root)) {
                if (const auto* scalar = std::get_if<Scalar>(value)) return *scalar;
            }
        }
        return std::make_shared<const Subject>(subject);
    }

    if (token == "true" || token == "false") return Scalar{token == "true"};
    if (token.front() == '"') return scalar(rules().catalog, "String", token, at);
    if (identifier(token)) return Scalar{Atom{token}};
    return Scalar{number(token, at)};
}

Question World::question(const Binding& binding) const {
    const auto& left = binding.key;
    const auto& at = binding.at;
    Question result;
    const auto root = relationshipRoot(left, at, [&](const auto& prefix) { return address(prefix); });
    if (root != "_") {
        if (root.front() != '@' && root.front() != '^') {
            at.fail("expected @source, ^type or _", "InvalidOperand", Phase::runtime);
        }
        result.source = endpoint(root, at);
    }

    result.path = left.substr(root.size() + 1);
    if (result.path != "_" && !symbol(result.path)) at.fail("invalid relationship " + result.path, "InvalidOperand", Phase::runtime);
    if (binding.value != "_") result.target = endpoint(binding.value, at);
    result.symmetric = binding.arrow == "<->";
    return result;
}

Value World::related(const std::optional<Scalar>& source, const std::string& path,
                     const std::optional<Scalar>& target, ReadSite site) const {
    const EvaluationDepth depth(path);
    return answers({source, path, target}, site);
}

Value World::answers(const Question& query, ReadSite site) const {
    return relations::answer(facts(query, site), query.path, query.source.has_value(), query.target.has_value());
}

Subject World::ask(const Question& query, const Request& input, bool iterate) {
    auto answer = answers(query);
    // A live question may initially have no matches. Its first result cannot
    // determine the shape of every later answer after the World grows.
    if (!iterate && !input.capture && input.predicates.empty() && input.projection.empty()) return {query};

    const bool refine = iterate || !input.predicates.empty() || input.projection == "random";
    if (std::holds_alternative<InstanceList>(answer) || (refine && std::holds_alternative<Facts>(answer))) {
        Derivation read;
        if (!iterate && !input.capture && input.projection != "value") {
            read = [query](const World& state) { return state.answers(query); };
        }
        return sequenceRequest(std::move(answer), input, std::move(read));
    }
    if (iterate || !input.predicates.empty()) {
        throw runtimeFailure("InvalidOperand", "expected a population of live individuals");
    }
    if (input.projection.empty() || input.projection == "value") return {answer};
    return {evaluation().projectValue(input, {Atom{input.path}, {}, answer})};
}

} // namespace strix
