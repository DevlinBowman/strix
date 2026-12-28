// Strata gives selected bindings a subject and a purpose. The catalog owns
// their references and Strix owns all computations, including rule bodies.
#pragma once

#include "language/functions/world_view.hpp"
#include "language/universe/roles.hpp"

#include <memory>

namespace strix {

namespace strata {
class Universe;
struct Consequences;

enum class Outcome { satisfied, failed, blocked };

// A resolved requirement stays blocked until the evaluator reaches it.
// A policy can decide membership without demanding the predicate.
struct Requirement {
    std::string name;
    Outcome outcome = Outcome::blocked;
    std::map<std::string, bool> predicates = {};
    std::vector<FieldRead> reads = {};
    // A predicate can test another selector. A false test can satisfy
    // the surrounding predicate, so it has its own outcome and reads.
    std::vector<std::vector<Requirement>> tests = {};
    std::string selected = {};
    std::vector<std::vector<Requirement>> sources = {};
    std::vector<std::string> requested = {};

    std::optional<bool> predicate() const {
        const auto found = predicates.find(name);
        if (found == predicates.end()) return {};
        return found->second;
    }
};

// Keep the mutation's result separate from the value allowed by its policy.
struct Proposal {
    std::string field;
    Scalar before;
    Scalar proposed;
    Scalar after;
    std::vector<FieldRead> reads;
};

struct Branches {
    std::vector<std::string> outputs;
    std::string fallback;
    enum class Coverage { ordered, unknown, complete, invalid };
    Coverage coverage = Coverage::ordered;

    bool peers() const { return coverage != Coverage::ordered; }
};
}

using UniverseSource = std::shared_ptr<const strata::Universe>;

struct Rulebook {
    UniverseSource universe;
    Declarations declarations;
    std::map<std::string, Annotations> bindingNotes;
    std::vector<std::string> order;
    std::vector<std::string> invariants;
    Symbols symbols;
    Catalog catalog;
    Functions functions;
    Functions clauses;
    std::map<std::string, strata::Branches> branches;
    std::map<std::string, std::string> subjectModels;

    const strata::Roles& roles() const;
    const Declaration& declaration(const std::string& name) const;
    bool hasClause(const std::string& name) const;
    bool selectsSubjects(const std::string& name) const;
    bool peerGroup(const std::string& name) const;
    std::vector<std::string> derivedFields(const std::string& model) const;
    const strata::Role& role(const std::string& name) const;
    bool performs(const std::string& name, strata::Effect effect) const;
    const std::vector<std::string>& selectors(const std::string& name) const;
    std::string selector(const std::string& name) const;
    std::map<std::string, std::string> relationshipTypes(const std::string& membership) const;
    std::vector<std::string> lineage(const std::string& type) const;
    Trace dependents(const std::string& type) const;

    strata::Selection selection(const std::string& name) const;
    std::string rejectedBy(const strata::Selection& selection, const InstanceId& id,
                           const Evaluation& evaluation, std::vector<strata::Requirement>* trace = nullptr) const;
    bool permits(const std::string& action) const;
    std::vector<strata::Proposal> proposal(const std::string& name, const InstanceId& id,
                                          const Evaluation& evaluation, const std::vector<Scalar>& arguments) const;
    strata::Consequences consequences(const strata::Selection& path, const expression::Mutation& mutation) const;
    std::vector<std::string> observers(const InstanceId& id, const std::string& field) const;
    void followField(const std::vector<std::string>& models, const std::string& field,
                     const std::function<bool(strata::Impact)>& visit,
                     const std::vector<std::string>& observers = {}) const;
};

} // namespace strix
