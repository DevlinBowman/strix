// Read the open positions and pipeline stages in a request, keeping all draws and actions unevaluated.
#include "inspection/description/reading.hpp"
#include "inspection/annotations.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"
#include "runtime/world.hpp"

namespace strix::inspection::reading {
namespace {

std::string ask(const Binding& link) {
    const auto& path = link.key;
    const auto& target = link.value;
    const auto dot = path.rfind('.');
    if (dot == std::string::npos) link.at.fail("expected a relationship path");

    const auto source = path.substr(0, dot);
    const auto key = path.substr(dot + 1);
    if (key == "_") {
        if (source == "_" && target == "_") return say("FindAllLinks");
        if (source == "_") return say("FindIncoming", {target});
        if (target == "_") return say("FindLinks", {source});
        return say("FindRelation", {source, target});
    }
    if (path.find("_.") == 0) {
        const auto route = path.substr(2);
        if (target == "_") return say("FindPairs", {route});
        return say("FindSource", {route, target});
    }

    const auto label = say("Traversal", {key, source});
    if (target == "_" && source.front() == '^') return say("DestinationType", {path});
    if (target == "_") return say("FindDestination", {label});
    return say("TestRelationship", {label, target});
}

std::string source(const World& world, const Request& query) {
    if (query.range) {
        const auto& range = *query.range;
        auto result = say("Range", {range.first, range.last});
        if (range.step.empty()) return result;
        return say("StepSize", {result, range.step});
    }
    if (query.question) return say("Answers", {relationship(*query.question, true)});
    if (query.selector == "_") return say("Population");
    if (!query.selector.empty()) {
        if (world.bound(query.selector)) return say("CheckAction", {query.selector});
        const auto action = world.rules().performs(query.selector, strata::Effect::update);
        return say(action ? "Targets" : "Members", {query.selector});
    }
    if (query.addressed) return expressionText(world, "@" + query.path);
    if (query.computation) return expressionText(world, query.computation->value);
    return expressionText(world, query.path);
}

} // namespace

std::string relationship(const Binding& link, bool asking) {
    const bool symmetric = link.arrow == "<->";
    if (!asking) {
        if (!symmetric && link.value.find('^') == 0) {
            return say("TypeRelationship", {link.key, link.value.substr(1)});
        }
        const auto form = symmetric ? "Symmetric" : "DirectedRelationship";
        return say(form, {link.key, link.value}) + ".";
    }
    const auto result = ask(link);
    return symmetric ? say("SymmetricQuestion", {result}) : result;
}

std::string action(const Rulebook& rules, const std::string& verb, const std::string& arguments) {
    const Binding input{{"<describe>"}, verb, arguments, {}};
    auto args = expression::operands(input, rules.symbols);
    if (args.empty()) args.push_back("_");
    for (auto& arg : args) {
        if (arg == "_") arg = say("CurrentEntry");
    }

    if (args.size() == 1) return say("ActionCall", {verb, args.front()});
    return say("ActionArguments", {verb, args.front(), join(Words(args.begin() + 1, args.end()))});
}

std::string question(const World& world, const std::string& text) {
    const Source at{"<describe>"};
    const auto query = request(text, at);
    if (query.question && query.predicates.empty() && query.projection.empty() && !query.capture) {
        return relationship(*query.question, true);
    }

    if (query.computation && query.predicates.empty() && query.projection.empty() && !query.capture) {
        return expressionSentence(world, query.computation->value);
    }

    auto result = source(world, query);
    for (const auto& stage : query.predicates) {
        if (stage.key == "?") {
            const auto words = expression::tokens(stage.value, at);
            if (tagExpression(words)) {
                if (query.predicates.size() != 1 || (!query.projection.empty() && query.projection != "count")) {
                    at.fail("expected a tag question with an optional ?count");
                }
                auto tags = tagPredicate(world, stage.value);
                for (const auto& input : tags.body.parameters) {
                    auto& term = tags.body.nodes.at(input.slot).text;
                    if (term.front() != '%') continue;
                    term = say(tags.live ? "TestTag" : "TestDirectTag", {term.substr(1)});
                }

                const auto condition = phrase(tags.body, tags.body.result);
                const auto match = say(tags.live ? "TagMembers" : "TagAddresses", {condition});
                if (query.projection.empty()) return match;
                return say("ReadExpression", {project(query, say("Answers", {match}))});
            }

            bool usesSubject = false;
            const auto condition = expressionText(world, stage.value, true, &usesSubject);
            if (!usesSubject) {
                if (query.predicates.size() == 1 && query.projection.empty() && !query.capture) {
                    return say("AskCondition", {condition});
                }
                result = condition;
                continue;
            }
            result = say("Selection", {condition});
            continue;
        }

        const auto verb = stage.value.substr(0, stage.value.find_first_of(" \t"));
        const bool output = library::output(verb);
        if (output || iteratorAction(world, verb)) {
            if (&stage != &query.predicates.back() || !query.projection.empty() || query.capture) {
                at.fail("an invocation must end the request");
            }
            const auto arguments = stage.value.substr(verb.size());
            std::string operation;
            if (output) {
                const auto form = library::canonical(verb) == "S.print" ? "PrintEntry" : "WriteEntry";
                if (expression::tokens(arguments, at) != Words{"_"}) at.fail("expected " + verb + " _");
                operation = say(form, {say("CurrentEntry")});
            } else {
                operation = action(world.rules(), verb, arguments);
            }
            return say("OrderedEach", {result, operation});
        }

        result = say("Refine", {result, expressionText(world, stage.value, true)});
    }

    result = project(query, result);
    if (query.capture) result = say("Capture", {result});
    const bool select = !query.selector.empty() && !world.bound(query.selector) &&
                        query.projection.empty() && !query.capture;
    return say(select ? "Select" : "ReadExpression", {result});
}

} // namespace strix::inspection::reading
