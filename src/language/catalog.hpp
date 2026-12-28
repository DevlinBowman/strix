// Own reusable definitions and field contracts independently of any live world.
// A reference names a definition, even if the world has no copies of it.
#pragma once

#include "language/symbols.hpp"
#include "language/functions/model.hpp"

#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace strix {

using Table = std::map<Reference, Scalar>;
using InstanceList = std::vector<InstanceId>;
using NumberList = std::vector<Number>;
struct Fact {
    Scalar source;
    std::string path;
    Scalar target;

    bool operator==(const Fact& other) const {
        return source == other.source && path == other.path && target == other.target;
    }
};

using Facts = std::vector<Fact>;
using Value = std::variant<Scalar, Table, InstanceList, NumberList, Facts, Ordered>;
using Fields = std::map<std::string, Value>;

struct Instance {
    std::string definition;
    Fields fields;

    // Keep the realized starting value only while a field differs from it.
    // Each copy starts clean, including any overrides supplied at creation.
    Fields originals = {};

    bool changed() const { return !originals.empty(); }
    bool changed(const std::string& key) const { return originals.count(key) != 0; }

    const Value* find(const std::string& key) const {
        const auto found = fields.find(key);
        return found == fields.end() ? nullptr : &found->second;
    }

    void assign(const std::string& key, Value value) {
        auto& current = fields.at(key);
        if (current == value) return;

        const auto original = originals.try_emplace(key, current).first;
        current = std::move(value);
        if (current == original->second) originals.erase(original);
    }
};

// Give hosts a checked view of a field, including the name that failed.
template<class T>
const T& get(const Fields& fields, const std::string& key) {
    const auto entry = fields.find(key);
    if (entry == fields.end()) throw runtimeFailure("Unbound", "missing field " + key);

    if constexpr (std::is_same_v<T, Table> || std::is_same_v<T, Ordered>) {
        if (const auto* value = std::get_if<T>(&entry->second)) return *value;
    } else if (const auto* scalar = std::get_if<Scalar>(&entry->second)) {
        if (const auto* value = std::get_if<T>(scalar)) return *value;
    }

    throw runtimeFailure("IncompatibleType", "unexpected value type for " + key);
}

struct Field {
    Source at;
    std::string type;
    std::string keyType;
    bool live = false;
    bool many = false;
    bool ordered = false;
};

struct Definition {
    Source at;
    std::string parent;
    std::map<std::string, Field> schema;
    Fields values;
    std::string rowKey = {};

    const Value* find(const std::string& key) const {
        const auto found = values.find(key);
        return found == values.end() ? nullptr : &found->second;
    }
};

using Declarations = std::map<std::string, Declaration>;

struct Module {
    Declarations definitions;
    Document opening;
    Symbols symbols;
    Functions functions;
    ExternalBindings bindings = ExternalBindings::data;
    std::vector<Binding> subjects = {};
    std::vector<Binding> output = {};
};

struct ReadContract {
    Evidence evidence;
    std::string type = {};
    bool derived = false;
    bool provided = false;
};

class Catalog {
public:
    static Catalog linkData(const Module& module);
    static Catalog link(const Module& module);
    static Catalog compile(const Declarations& declarations, const ExternalTypes& roles = {});
    bool knows(const std::string& name) const;
    bool instantiable(const std::string& name) const;

    const auto& definitions() const { return records; }
    const Definition& definition(const std::string& name) const;
    bool is(const std::string& name, const std::string& category) const;
    void provideRelationship(const std::string& key, const std::string& type);
    void observeRelationship(const std::string& base, const std::string& key);
    void declareProperty(const std::string& name, const std::string& subject, const std::string& result);
    ReadContract read(const std::string& base, const std::string& field,
                      const std::string& expected = {}, bool live = true) const;
    Evidence evidence(const std::string& base, const std::string& field, const std::string& type) const {
        return read(base, field, type).evidence;
    }

    const Fields& boundValues(const std::string& name) const;
    using LiveType = std::function<std::string(const std::string&)>;
    Fields realize(const Declaration& request, const LiveType& lookup = {}) const;

private:
    std::map<std::string, Definition> records;
    ExternalTypes external;
    std::map<std::string, std::string> individuals;
    std::map<std::string, std::set<std::string>> observed;
    std::map<std::string, std::string> provided;

    struct Property {
        std::string subject;
        std::string result;
    };
    std::map<std::string, Property> properties;
};

Number number(const std::string& text, const Source& at);

} // namespace strix
