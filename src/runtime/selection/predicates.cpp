// Keep nested tests and property reads in the enclosing decision's view
// of the world. The same subject shares decisions and their evidence.
#include "runtime/selection/selection.hpp"
#include "language/universe/universe.hpp"

namespace strix::strata {

std::optional<Reference> SelectionRun::state(const std::string& property, Path* trace, std::size_t depth) {
    rules.symbols.require(property);
    if (!rules.peerGroup(property)) throw runtimeFailure("IncompatibleType", "expected a state group, got " + property, property);

    // All outcomes share a source and a single cached decision. A refusal
    // before the outcome means the property does not apply to this subject.
    for (const auto& outcome : rules.branches.at(property).outputs) {
        const auto rejected = rejectedBy(rules.selection(outcome), trace, depth);
        if (rejected.empty()) return Reference{outcome, true};
        if (rejected != outcome) break;
    }
    return {};
}

bool SelectionRun::test(const expression::Function& body, const std::vector<Deferred>& inputs,
                        Requirement* step, std::size_t depth) {
    const auto nested = [&](const std::string& type, const InstanceId& subject, auto check) {
        if (depth >= 64 || !remaining) body.at.fail("membership limit exceeded at ^" + type);
        --remaining;

        auto* trace = step ? &step->tests.emplace_back() : nullptr;
        if (subject == id) return check(*this, trace);

        SelectionRun other{rules, subject, evaluation};
        return check(other, trace);
    };

    auto context = evaluation;
    context.memberOf = [&](const std::string& type, const InstanceId& subject) {
        return nested(type, subject, [&](SelectionRun& run, Path* trace) {
            return run.rejectedBy(rules.selection(type), trace, depth + 1).empty();
        });
    };
    context.derive = [&](const std::string& property, const InstanceId& subject) {
        return nested(property, subject, [&](SelectionRun& run, Path* trace) {
            return run.state(property, trace, depth + 1);
        });
    };

    auto tests = inputs;
    for (std::size_t i = inputs.size() + 1; i < body.parameters.size(); ++i) {
        const auto& input = body.nodes[body.parameters[i].slot];
        tests.emplace_back([&, type = input.text.substr(1)](const Evaluation& view) {
            return Location{view.memberOf(type, id)};
        });
    }

    auto* reads = step ? &step->reads : nullptr;
    return std::get<bool>(context.evaluate(body, {id}, reads, tests));
}

bool SelectionRun::accepts(const std::string& name, strata::Requirement* step, std::size_t depth) {
    const auto predicate = [&] {
        const auto value = test(rules.clauses.at(name), {}, step, depth);
        if (step) step->predicates.emplace(name, value);
        return value;
    };
    const auto& result = rules.role(name).result;
    try {
        if (result.empty()) return predicate();

        const auto& type = rules.declaration(name).parent;
        const Deferred decision = [&](const Evaluation&) { return Location{predicate()}; };
        return std::get<bool>(rules.universe->invoke(type, result, {true}, {decision}));
    } catch (const UnmetMembership&) {
        // Reject a demanded helper's unmet input even when a custom policy
        // would invert a false predicate. Skipped branches impose no check.
        return false;
    }
}

} // namespace strix::strata
