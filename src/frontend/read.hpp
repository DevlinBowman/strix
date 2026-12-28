// Keep declarations and their ordered bindings independent of any game vocabulary.
// Source locations travel with each contribution across file boundaries.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <map>
#include <string>
#include <variant>
#include <vector>

namespace strix {

enum class Layer { strix, universe, world };
enum class Phase { reader, discovery, runtime };

struct Source {
    std::string file;
    std::size_t line = 0;
    std::size_t valueColumn = 0; // Byte offset within a compact header or a row of peer expressions.

    std::string location() const;
    [[noreturn]] void fail(const std::string& message, const std::string& type = "InvalidDeclaration",
                           Phase phase = Phase::reader) const;
};

using ExternalValue = std::variant<std::string, std::int32_t, bool>;
using Provider = std::function<ExternalValue(const std::string&, const Source&)>;
using Providers = std::map<std::string, Provider>;

struct Annotation {
    Source at;
    char mark;
    std::string key;
    std::string value;
    std::string original = {};
};

using Annotations = std::vector<Annotation>;

struct Binding {
    Source at;
    std::string key;
    std::string value;
    std::vector<Binding> entries;
    std::vector<std::string> references = {};
    std::string arrow = {};
    bool live = false;
    bool ordered = false;
    Annotations annotations = {};
    std::string original = {};
    bool expressionRows = false; // The enclosing contract owns these ordered expressions.
    bool inlineRecord = false; // Source declares the referenced definition at this binding.
};

struct Declaration {
    Source at;
    bool instance;
    std::string name;
    std::string parent;
    std::vector<Binding> bindings;
    std::string result = {}; // An arrow declares a function, including an open result (_).

    bool openingBindings = false;
    bool contribution = false;

    // Relinking a running World must preserve an anonymous request's spelling
    // while making its allocated ID available to later contributions.
    std::string allocated = {};
    std::string question = {}; // Original question for a compact Filter declaration.

    Annotations annotations = {};

    // Only a named row can be selected by key through an ordered field.
    std::string rowKey = {};

    std::size_t headerBindings() const { return question.empty() ? 0 : 2; }
    const std::string& identity() const { return allocated.empty() ? name : allocated; }

    bool anonymous() const { return !instance && name == "_"; }
};

using Document = std::vector<Declaration>;

Binding readBinding(const Source& at, const std::string& text, bool function = false);
const Binding& required(const Declaration& item, const std::string& key);

bool identifier(const std::string& text);
bool symbol(const std::string& text);
std::vector<std::string> conceptReferences(const std::string& value);
std::vector<Binding> takeOutput(Document& source);
Document read(std::istream& input, const std::string& file = "<input>", const Providers& providers = {});
Document readFiles(const std::vector<std::string>& files, const Providers& providers = {});

} // namespace strix
