// Resolve related selectors for one subject in one live or projected state.
// Outcomes are shared only within that evaluation, never across writes.
#pragma once

#include "interpreter/evaluation.hpp"
#include "language/rules/rules.hpp"

namespace strix::strata {

using Path = std::vector<Requirement>;

class SelectionRun {
public:
    SelectionRun(const Rulebook& rules, const InstanceId& id, const Evaluation& evaluation)
        : rules(rules), id(id), evaluation(evaluation) {}

    bool test(const expression::Function& body, const std::vector<Deferred>& inputs,
              Requirement* step = nullptr, std::size_t depth = 0);
    std::optional<Reference> state(const std::string& property, Path* trace = nullptr, std::size_t depth = 0);
    std::string rejectedBy(const Selection& path, Path* trace = nullptr, std::size_t depth = 0);

private:
    const Rulebook& rules;
    InstanceId id;
    const Evaluation& evaluation;
    std::size_t remaining = 100000;
    std::map<std::string, bool> sources;
    std::map<std::string, Requirement> decisions;

    void checkRelationships(const std::string& name, Requirement* step) const;
    bool accepts(const std::string& name, Requirement* step, std::size_t depth);
    bool matches(const std::string& name, Requirement* step, std::size_t depth);
    bool any(const Selection& path, std::vector<Path>* evidence, std::size_t depth);
};

} // namespace strix::strata
