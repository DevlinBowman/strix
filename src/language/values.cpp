// Interpret literals only after a field supplies their expected type.
// Typed tables constrain both positions and never silently overwrite a key.
#include "language/values.hpp"
#include "frontend/source/strings.hpp"

#include <charconv>

namespace strix {

static constexpr auto sourceFile = "src/language/values.cpp";

std::string literalType(const std::string& value) {
    if (value.empty()) return {};
    if (value.front() == '"') return "String";
    if (value == "true" || value == "false") return "Boolean";
    if (value.find_first_of("-0123456789") == 0) return "Integer";
    if (identifier(value)) return "Atom";
    return {};
}

Number number(const std::string& text, const Source& at) {
    Number value = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        at.fail("expected a 32-bit integer, got '" + text + "'", "InvalidConversion");
    }

    return value;
}

const std::map<std::string, NativeType>& primitives() {
    static const std::map<std::string, NativeType> types{
        {"Integer", {{sourceFile, __LINE__}, "Signed 32-bit integer from -2147483648 to 2147483647."}},
        {"String", {{sourceFile, __LINE__}, "Text enclosed in double quotes."}},
        {"Boolean", {{sourceFile, __LINE__}, "Either true or false."}},
        {"Atom", {{sourceFile, __LINE__}, "A bare identifier used as a value."}},
        {"Application", {{sourceFile, __LINE__}, "A specified operation and its written inputs, held without execution."}},
        {"Occurrence", {{sourceFile, __LINE__}, "The retained result of one successful execution."}},
    };
    return types;
}

bool primitive(const std::string& name) {
    return primitives().count(name) != 0;
}

static std::string typeName(const Catalog& catalog, const std::string& token, const Source& at) {
    if (token.empty() || token.front() != '^') at.fail("expected ^Type, got '" + token + "'");

    const auto name = token.substr(1);
    if (!primitive(name) && !catalog.knows(name)) at.fail("unknown type " + token);
    return name;
}

Field fieldType(const Catalog& catalog, const Binding& binding) {
    if (!binding.value.empty()) {
        const auto type = typeName(catalog, binding.value, binding.at);
        const bool live = binding.live || !binding.arrow.empty();
        if (live && primitive(type)) binding.at.fail("expected a live subject type");

        return {binding.at, type, {}, live, !binding.arrow.empty(), binding.ordered};
    }

    if (binding.entries.size() != 1) binding.at.fail("expected one ^Category : ^Type");
    const auto& entry = binding.entries.front();
    const auto key = typeName(catalog, entry.key, entry.at);
    if (primitive(key)) entry.at.fail("table keys must refer to definitions");

    return {binding.at, typeName(catalog, entry.value, entry.at), key};
}

static Reference reference(const Catalog& catalog, const std::string& type,
                           const std::string& token, const Source& at) {
    if (token.empty() || token.front() != '@') at.fail("expected a reference to ^" + type);

    const auto name = token.substr(1);
    if (!catalog.knows(name)) at.fail("unknown definition " + token);
    if (!catalog.is(name, type)) at.fail(token + " does not satisfy ^" + type);

    return {name};
}

Scalar scalar(const Catalog& catalog, const std::string& type,
                     const std::string& text, const Source& at) {
    if (text.empty()) at.fail("missing value for ^" + type);
    if (type == "Integer") return number(text, at);
    if (type == "Boolean") {
        if (text == "true") return true;
        if (text == "false") return false;
        at.fail("expected true or false");
    }
    if (type == "Atom") {
        if (!identifier(text)) at.fail("expected a bare atom");
        return Atom{text};
    }
    if (type == "String") return readText(text, at);

    return reference(catalog, type, text, at);
}

Value fieldValue(const Catalog& catalog, const Field& field, const Binding& binding) {
    if (field.ordered != binding.ordered) binding.at.fail("ordered field mismatch for " + binding.key);
    if (field.ordered) return orderedValues(catalog, binding, field.type);
    if (field.keyType.empty()) return scalar(catalog, field.type, binding.value, binding.at);
    if (!binding.value.empty()) binding.at.fail("expected a table for " + binding.key);

    Table result;
    for (const auto& entry : binding.entries) {
        const auto key = reference(catalog, field.keyType, entry.key, entry.at);
        const auto value = scalar(catalog, field.type, entry.value, entry.at);

        const auto added = result.emplace(key, value);
        if (!added.second) entry.at.fail("duplicate key " + entry.key);
    }
    return result;
}

} // namespace strix
