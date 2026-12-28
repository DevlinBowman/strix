// Follow the guarantees supplied by selectors before any instance exists.
#include "language/rules/rules.hpp"

#include <algorithm>

namespace strix {

namespace {

using Names = std::vector<std::string>;

// Alternatives guarantee only the ancestors common to every route.
const Names& ancestors(const Rulebook& rules, const std::string& type,
                       std::map<std::string, Names>& cache) {
    const auto [entry, fresh] = cache.try_emplace(type);
    auto& result = entry->second;
    if (!fresh) return result;

    const auto path = rules.selection(type);
    result.assign(path.filters.rbegin(), path.filters.rend());
    const auto& sources = path.alternatives;
    if (sources.empty()) {
        auto model = path.model;
        while (!model.empty()) {
            result.push_back(model);
            model = rules.catalog.definition(model).parent;
        }
        return result;
    }

    auto common = ancestors(rules, sources.front(), cache);
    for (std::size_t i = 1; i < sources.size(); ++i) {
        const auto& other = ancestors(rules, sources[i], cache);
        const auto missing = [&](const std::string& name) {
            return std::find(other.begin(), other.end(), name) == other.end();
        };
        common.erase(std::remove_if(common.begin(), common.end(), missing), common.end());
    }
    result.insert(result.end(), common.begin(), common.end());
    return result;
}

} // namespace

std::vector<std::string> Rulebook::lineage(const std::string& type) const {
    symbols.require(type);
    if (!catalog.instantiable(type) && (!performs(type, strata::Effect::membership) || peerGroup(type))) {
        throw runtimeFailure("IncompatibleType", "expected a membership or definition, got ^" + type, type);
    }

    std::map<std::string, Names> cache;
    return ancestors(*this, type, cache);
}

} // namespace strix
