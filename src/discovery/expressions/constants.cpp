// Inspect only demanded, closed operands. Reuse checked runtime operations and never invoke user code.
#include "discovery/expressions/discover.hpp"
#include "language/functions/operations.hpp"
#include "language/sequences/access.hpp"
#include "language/values.hpp"

namespace strix::expression {
namespace {

struct Constants {
    const Function& body;
    const Catalog& catalog;
    Symbols& symbols;
    std::map<Slot, std::optional<Scalar>> known;

    std::optional<Scalar> read(Slot slot) {
        const auto [entry, fresh] = known.try_emplace(slot);
        if (!fresh || known.size() > 256) return entry->second;

        const auto& node = body.nodes[slot];
        try {
            entry->second = compute(node);
        } catch (Failure& failure) {
            if (symbols.find(body.name)->issue) throw;
            auto& finding = failure.diagnostic;
            finding.phase = Phase::discovery;
            finding.operation = node.text;
            symbols.explain(finding, body.name, node.site);
            symbols.block(body.name, std::move(finding));
            throw;
        }
        return entry->second;
    }

    std::optional<Scalar> compute(const Node& node) {
        const auto& args = node.inputs;
        const auto& op = node.text;
        const auto& at = node.at;
        if (node.kind == Kind::literal) return scalar(catalog, node.type, op, at);
        if (node.kind == Kind::local) return read(args.front());
        if (node.kind == Kind::choice) {
            const auto test = read(args.front());
            if (!test) return {};
            return read(args[truth(*test, at) ? 1 : 2]);
        }
        if (node.kind == Kind::unary) {
            const auto input = read(args.front());
            if (!input) return {};
            if (op == "#") return sequence::length(*input, at);
            return unary(op, *input, at);
        }
        if (node.kind == Kind::index) {
            const auto source = read(args[0]);
            const auto first = read(args[1]);
            if (!first || !std::holds_alternative<Number>(*first)) return {};

            const auto start = std::get<Number>(*first);
            std::optional<Number> last;
            if (args.size() == 3) {
                const auto end = read(args[2]);
                if (!end || !std::holds_alternative<Number>(*end)) return {};
                last = std::get<Number>(*end);
            }
            if (!source) {
                const auto& type = body.nodes[args[0]].type;
                if (type == "String" || type.find('+') == 0) sequence::checkStart(start, type != "String", at);
                return {};
            }
            return std::get<Scalar>(sequence::select(*source, start, last, at));
        }
        if (node.kind == Kind::call || node.kind == Kind::ordered || node.kind == Kind::application) {
            for (const auto input : args) read(input);
            return {};
        }
        if (node.kind != Kind::binary) return {};

        const auto left = read(args[0]);
        if (op == "and" || op == "or") {
            if (!left) return {};
            if (truth(*left, at) == (op == "or")) return left;
        }
        const auto right = read(args[1]);
        if (!right) return {};
        if (!left) {
            if ((op == "/" || op == "%") && std::holds_alternative<Number>(*right)) {
                divisor(std::get<Number>(*right), at);
            }
            return {};
        }
        return binary(op, *left, *right, at);
    }
};

} // namespace

void checkConstants(const Function& body, const Catalog& catalog, Symbols& symbols) {
    const auto* entry = symbols.find(body.name);
    if (!entry || entry->issue || body.nodes.empty()) return;

    Constants constants{body, catalog, symbols, {}};
    try {
        if (!body.action()) constants.read(body.result);
        for (const auto& step : body.steps) constants.read(step.result);
        for (const auto& mutation : body.mutations) {
            constants.known.clear();
            constants.read(mutation.result);
        }
    } catch (const Failure&) {
        // The innermost expression supplied the finding. Other declarations remain independent.
    }
}

} // namespace strix::expression
