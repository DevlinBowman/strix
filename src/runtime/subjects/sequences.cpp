// Apply the same filters to ranges, ordered items and rows. Keep the original
// source and linked operands when a question must follow the current World.
#include "runtime/world.hpp"
#include "language/sequences/combine.hpp"
#include "language/values.hpp"

#include <algorithm>

namespace strix {
namespace {

template<class Items>
void retain(Items& items, const InlineExpression& test, const Evaluation& view, const std::vector<Deferred>& inputs) {
    const auto excluded = [&](const Scalar& item) {
        return !std::get<bool>(view.evaluate(test.body, {item}, nullptr, inputs));
    };
    items.erase(std::remove_if(items.begin(), items.end(), excluded), items.end());
}

std::string commonType(const Ordered& items, const Evaluation& context, const Source& at) {
    if (items.empty()) return {};

    const bool references = std::holds_alternative<Reference>(items.front());
    const auto type = references ? std::string{} : context.typeOf(items.front(), at);
    const auto compatible = [&](const Scalar& item) {
        if (references) return std::holds_alternative<Reference>(item);
        return context.typeOf(item, at) == type;
    };
    if (!std::all_of(items.begin(), items.end(), compatible)) {
        at.fail("a predicate requires a common item type", "InvalidOperand", Phase::runtime);
    }
    return type;
}

} // namespace

Subject World::sequenceRequest(Value values, const Request& input, Derivation source) {
    if (std::holds_alternative<Facts>(values)) normalizeSequence(values, {"<request>"});
    auto* items = std::get_if<Ordered>(&values);
    const bool refine = !input.predicates.empty() && items && !items->empty();
    if (std::holds_alternative<InstanceList>(values) || refine || input.projection == "lowest") {
        if (auto ids = Population::individuals(values)) {
            Population group{"_"};
            if (source) group.source = std::move(source);
            else group.captured = std::move(ids);

            return populationRequest(std::move(group), input);
        }
    }

    const auto context = evaluation();
    const bool follow = source && input.projection.empty() && !input.predicates.empty();
    std::vector<InlineExpression> filters;
    for (const auto& filter : input.predicates) {
        if (items && items->empty() && !follow) break;

        auto symbols = book->symbols;
        const auto type = items ? commonType(*items, context, filter.at) : "Integer";
        auto test = predicate(symbols, "..", type, filter);
        if (follow) {
            filters.push_back(std::move(test));
            continue;
        }

        const auto view = context.withSymbols(symbols);
        if (items) retain(*items, test, view, defer(test));
        else retain(std::get<NumberList>(values), test, view, defer(test));
    }

    if (follow) {
        Derivation read = [source = std::move(source), filters = std::move(filters)](const World& state) {
            auto current = source(state);
            normalizeSequence(current, filters.front().body.at);
            auto* rows = std::get_if<Ordered>(&current);
            if (!rows) throw runtimeFailure("InvalidOperand", "expected an ordered result");

            auto symbols = state.rules().symbols;
            symbols.declareQuery("..");
            const auto view = state.evaluation().withSymbols(symbols);
            for (const auto& test : filters) retain(*rows, test, view, state.defer(test));

            return current;
        };
        return {std::move(read)};
    }

    if (input.projection.empty() || input.projection == "value") return {std::move(values)};
    if (input.projection == "exists") return {Value{Scalar{true}}};
    if (input.projection == "random") {
        const auto size = items ? items->size() : std::get<NumberList>(values).size();
        if (!size) throw MissingSubject(items ? "empty ordered selection" : "empty range selection");

        std::uniform_int_distribution<std::size_t> pick(0, size - 1);
        const auto index = pick(draws);
        if (items) return {sequence::unpack((*items)[index])};
        return {Value{Scalar{std::get<NumberList>(values)[index]}}};
    }

    throw runtimeFailure("InvalidOperand", "cannot request ?" + input.projection + " on a sequence");
}

} // namespace strix
