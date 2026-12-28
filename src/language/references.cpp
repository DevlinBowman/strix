// Use the longest known identity in a path. A qualified declaration keeps
// its own address even if a shorter prefix is also an instance or definition.
#include "language/symbols.hpp"
#include "standard/library.hpp"
#include "language/values.hpp"

namespace strix {

bool addressPath(const std::string& path, bool relative) {
    std::size_t start = 0;
    while (true) {
        const auto dot = path.find('.', start);
        const auto part = path.substr(start, dot - start);
        if (!identifier(part) && !((relative || start > 0) && part == "^")) return false;
        if (dot == std::string::npos) return true;

        start = dot + 1;
    }
}

Address Symbols::address(const std::string& name, const NameTest& local, const NameTest& live) const {
    const auto prefix = name.substr(0, name.find(".^"));
    Address result{Address::Kind::unresolved, prefix, {}};
    while (true) {
        auto& root = result.root;
        const auto* entry = find(root);
        if ((entry && entry->defined()) || library::identity(root)) {
            result.kind = Address::Kind::definition;
        } else if (local && local(root)) {
            result.kind = Address::Kind::local;
        } else if (find("; " + root) || (live && live(root))) {
            result.kind = Address::Kind::instance;
        } else {
            const auto dot = root.rfind('.');
            if (dot == std::string::npos) {
                root = prefix;
                break;
            }
            root.resize(dot);
            continue;
        }
        break;
    }

    auto start = result.root.size();
    while (start < name.size()) {
        const auto end = name.find('.', start + 1);
        result.fields.push_back(name.substr(start + 1, end - start - 1));
        start = end;
    }
    return result;
}

void Symbols::propertyRead(const std::string& name, Use use) {
    use.property = true;
    entries.at(name).users.push_back(std::move(use));
}

void Symbols::instanceRead(const std::string& name, const Use& use) {
    entries.at("; " + name).users.push_back(use);
}

void Symbols::reference(const std::string& owner, const std::string& key,
                        const std::string& token, const Source& at, bool call) {
    if (token.empty() || (token.front() != '^' && token.front() != '@')) return;

    const auto name = token.substr(1);
    if (!symbol(name)) at.fail("invalid reference " + token);

    auto& target = entries[name];
    if (primitive(name)) target.universe = "Strix";
    target.users.push_back({owner, key, token, at, call});
}

} // namespace strix
