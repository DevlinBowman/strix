// Compare the execution plans independently of source locations and editor
// metadata. Report the first difference in the compiler's one-based slots.
#include "program.hpp"

namespace bootstrap {
using namespace strix::expression;

static bool sameInput(const Parameter& a, const Parameter& b) {
    return a.slot == b.slot && a.open == b.open && a.live == b.live && a.membership == b.membership;
}

static bool sameNode(const Node& a, const Node& b) {
    return a.kind == b.kind && a.text == b.text && a.type == b.type && a.inputs == b.inputs &&
           a.callee == b.callee && a.addressed == b.addressed && a.refined == b.refined;
}

std::size_t Program::compareCode(const Program& other) const {
    if (size() != other.size()) throw std::runtime_error("different function counts");

    std::size_t count = 0;
    for (const auto& [name, expected] : module.functions) {
        const auto found = other.module.functions.find(name);
        if (found == other.module.functions.end()) throw std::runtime_error("missing function " + name);

        const auto& actual = found->second;
        if (expected.parameters.size() != actual.parameters.size() || expected.output != actual.output) {
            throw std::runtime_error("different signature for " + name);
        }

        for (std::size_t i = 0; i < expected.parameters.size(); ++i) {
            if (!sameInput(expected.parameters[i], actual.parameters[i])) {
                throw std::runtime_error("different input " + std::to_string(i + 1) + " in " + name);
            }
        }

        if (expected.result != actual.result || expected.nodes.size() != actual.nodes.size()) {
            throw std::runtime_error("different result slot or graph size in " + name);
        }

        for (std::size_t i = 0; i < expected.nodes.size(); ++i) {
            if (!sameNode(expected.nodes[i], actual.nodes[i])) {
                throw std::runtime_error("different instruction at slot " + std::to_string(i + 1) + " in " + name);
            }
        }
        count += expected.nodes.size();
    }
    return count;
}

} // namespace bootstrap
