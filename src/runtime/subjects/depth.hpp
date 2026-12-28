// A relationship or action question can ask another question through a new evaluator.
// Bound nesting across those new evaluation frames, including recursive rules.
#pragma once

#include "language/diagnostics/diagnostic.hpp"

namespace strix {

class EvaluationDepth {
public:
    explicit EvaluationDepth(const std::string& name) {
        if (depth >= 48) throw runtimeFailure("EvaluationLimit", "evaluation nesting limit exceeded at " + name, name);
        ++depth;
    }

    ~EvaluationDepth() { --depth; }
    EvaluationDepth(const EvaluationDepth&) = delete;
    EvaluationDepth& operator=(const EvaluationDepth&) = delete;

private:
    inline static thread_local unsigned depth = 0;
};

} // namespace strix
