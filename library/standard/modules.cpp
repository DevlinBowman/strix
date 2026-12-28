// Project the registered library hierarchy as ordinary typed fields. The
// registry remains the only owner of names, signatures and native calls.
#include "standard/library.hpp"

namespace strix::library {

std::optional<Reference> identity(const std::string& name) {
    if (name.empty() || name.front() != 'S') return {};
    const bool full = name == "Strix" || name.find("Strix.") == 0;
    if (!full && name != "S" && !qualified(name)) return {};

    const auto key = full ? canonical("^" + name) : name;
    if (!declarations().count(key)) return {};
    return Reference{key, false, Layer::strix};
}

const std::map<std::string, Definition>& modules() {
    static const auto groups = [] {
        std::map<std::string, Definition> result;
        for (const auto& [name, item] : declarations()) {
            if (!find(name)) result[name].at = item.at;
            const auto split = name.rfind('.');
            if (split == std::string::npos) continue;

            const auto key = name.substr(split + 1);
            auto& module = result[name.substr(0, split)];
            module.schema.emplace(key, Field{item.at, name, {}});
            module.values.emplace(key, Reference{name, false, Layer::strix});
        }
        return result;
    }();
    return groups;
}

} // namespace strix::library
