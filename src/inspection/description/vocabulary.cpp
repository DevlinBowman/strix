// Load native readings once, outside World symbols. Format only literal metadata with the S.format implementation.
#include "inspection/description/reading.hpp"
#include "standard/operations.hpp"
#include "inspection/readings/sources.hpp"
#include "frontend/source/strings.hpp"

#include <iterator>
#include <sstream>

namespace strix::inspection {

const Document& readingDefinitions() {
    static const auto definitions = [] {
        Document result;
        for (const auto& source : native::readings) {
            std::istringstream input(source.text);
            auto items = read(input, source.path);
            result.insert(result.end(), std::make_move_iterator(items.begin()), std::make_move_iterator(items.end()));
        }
        return result;
    }();
    return definitions;
}

const Declaration* nativeDeclaration(const std::string& address) {
    if (address.find("Strix.") != 0) return nullptr;

    const auto name = address.substr(6);
    for (const auto* document : {&diagnosticDefinitions(), &readingDefinitions()}) {
        for (const auto& item : *document) {
            if (item.name == name) return &item;
        }
    }
    return nullptr;
}

namespace reading {

const Annotation* note(const Annotations& notes, const std::string& name) {
    const Annotation* found = nullptr;
    for (const auto& entry : notes) {
        if (entry.mark != '-' || entry.key != name) continue;
        if (found && entry.value != found->value) entry.at.fail("ambiguous " + name + " metadata");
        found = &entry;
    }
    return found;
}

namespace {

struct Vocabulary {
    std::map<std::string, const Annotation*> templates;
    std::map<std::string, std::string> operators;

    Vocabulary() {
        for (const auto& item : readingDefinitions()) {
            const auto* pattern = note(item.annotations, "Reading");
            if (!pattern) continue;
            if (!templates.emplace(item.name, pattern).second) item.at.fail("duplicate reading " + item.name);

            const auto* mark = note(item.annotations, "Mark");
            if (!mark || item.parent != "BinaryOperator") continue;

            const auto op = readText(mark->value, mark->at);
            if (!operators.emplace(op, item.name).second) mark->at.fail("duplicate operator reading " + op);
        }
    }
};

const Vocabulary& vocabulary() {
    static const Vocabulary index;
    return index;
}

std::string format(const Annotation& pattern, const Words& values) {
    const auto source = readText(pattern.value, pattern.at);
    for (const unsigned char ch : source) {
        if (ch < 32 || ch == 127) pattern.at.fail("expected a single line of reading text");
    }

    const Ordered arguments(values.begin(), values.end());
    const auto result = library::conversion::format({Scalar{source}, arguments}, pattern.at);
    return library::text(result);
}

} // namespace

std::string say(const std::string& name, const Words& values) {
    const auto& index = vocabulary().templates;
    const auto found = index.find(name);
    if (found == index.end()) throw std::runtime_error("missing reading for " + name);

    return format(*found->second, values);
}

std::string binary(const std::string& op, const Words& operands) {
    const auto& index = vocabulary().operators;
    const auto found = index.find(op);
    if (found == index.end()) throw std::runtime_error("missing reading for operator " + op);

    return say(found->second, operands);
}

std::string contract(const Annotations& notes, const std::string& value, const std::string& fallback) {
    const auto* pattern = note(notes, "Reading");
    if (!pattern) return fallback;

    return format(*pattern, {value});
}

std::string join(const Words& items, const std::string& separator) {
    std::string result;
    for (const auto& item : items) {
        if (!result.empty()) result += separator;
        result += item;
    }
    return result;
}

std::string ordered(const Words& items) {
    if (items.empty()) return say("EmptyCollection");
    return say("OrderedValue", {join(items)});
}

} // namespace reading
} // namespace strix::inspection
