// Preserve the participants, reads and decisions behind a result. Inspection
// and later computation can use these records without replaying an operation.
#pragma once

#include "interpreter/evaluation.hpp"
#include "language/program.hpp"
#include "runtime/zones/collections.hpp"

#include <cstdint>

namespace strix {

struct Relationship {
    std::string source;
    std::string relation;
    InstanceId target;
    strata::Effect effect;
};

struct Relationships {
    std::vector<std::string> lineage;
    std::vector<Relationship> edges;
    std::map<std::string, Failure> issues;
};

struct Eligibility {
    using Outcome = strata::Outcome;

    InstanceId subject;
    std::shared_ptr<const Rulebook> rules;
    std::map<InstanceId, Instance> observed = {};
    std::string rejectedBy = {};
    std::vector<strata::Requirement> steps = {};

    bool accepted() const { return rejectedBy.empty(); }
    const auto& lineage() const { return steps; }
    std::string reason() const;
};

// A caller can retain the links and decisions observed while resolving a
// path. Ordinary reads leave no history behind.
struct Resolution {
    std::vector<FieldRead> reads;
    std::vector<Eligibility> decisions;
};

// A forecast and a successful write both retain their own admission and
// mutation evidence. A difference between two 32-bit values can take 33 bits.
struct Composition;

struct Change {
    std::vector<strata::Proposal> writes;
    Eligibility admission;
    std::vector<Scalar> arguments = {};
    std::shared_ptr<const Composition> composition = {};

    const std::string& action() const { return admission.steps.back().name; }
    const Binding& mutation() const;
    std::vector<Assignment> assignments() const;
    const expression::Function* policy() const;

    const strata::Proposal& single() const {
        if (writes.size() != 1) throw runtimeFailure("InvalidOperand", "expected exactly one mutation", action());
        return writes.front();
    }

    std::int64_t delta() const {
        const auto& write = single();
        const auto* start = std::get_if<Number>(&write.before);
        const auto* end = std::get_if<Number>(&write.after);
        if (!start || !end) throw runtimeFailure("InvalidOperand", "delta requires an integer change");

        return static_cast<std::int64_t>(*end) - *start;
    }
};

struct MembershipChange {
    std::string selector;
    bool matches;
    std::vector<std::string> actions;
    // The first failed requirement on the side where membership is false.
    std::string rejectedBy;
    InstanceId subject;
};

struct Preview {
    Change change;
    std::vector<MembershipChange> membership;
};

// An actor's slot identifies the rule used for this invocation. Keep that
// attribution alongside the ordinary action evidence or zone movement.
struct Performance {
    InstanceId actor;
    std::string slot;
    Reference operation;
    std::variant<Preview, Change, Movement> effect;
};

struct Invocation {
    Performance result;
    std::vector<Scalar> arguments;
    Execution mode;
    bool iterated = false;
    std::shared_ptr<const World> projected = {};
};

struct Attempt {
    std::size_t row;
    Application request;
    std::variant<Invocation, Diagnostic> outcome;
};

struct Composition {
    std::vector<Attempt> attempts;
};

// Keep evidence separate from the result so two subjects can return the
// same declaration while retaining their own observations.
struct Observation {
    Scalar value;
    std::vector<FieldRead> reads;
    std::vector<Eligibility> decisions;
};

// Retain a direct call's inputs and observations from the same evaluation as its result.
struct CallTrace {
    std::string function;
    std::vector<Scalar> arguments;
    Observation result;

    Failure refusal(const Rulebook& rules, const std::string& detail) const;
};

// Preserve the actual failed check for hosts that can display its evidence.
struct Refusal : Failure {
    Eligibility decision;

    explicit Refusal(Eligibility result);
};

} // namespace strix
