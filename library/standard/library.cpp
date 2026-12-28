// Register each operation once. The parser, linker, evaluator and inspector use the same contract.
#include "standard/operations.hpp"

namespace strix::library {

static constexpr auto sourceFile = "library/standard/library.cpp";

std::string canonical(const std::string& name) {
    if (name == "^Strix" || name.find("^Strix.") == 0) return "S" + name.substr(6);
    return name;
}

bool qualified(const std::string& name) {
    return name.find("S.") == 0 || name.find("^Strix.") == 0;
}

bool output(const std::string& name) {
    const auto* operation = find(name);
    return operation && operation->output != Output::none;
}

std::string annotation(const std::string& type) {
    if (type.empty()) return "_";
    if (type == "+") return "+ _";
    if (type.front() == '+') return "+ ^" + type.substr(1);
    return "^" + type;
}

using Parameter = std::pair<std::string, std::string>;

static Registry build() {
    Registry entries;
    const auto add = [&](std::size_t line, const std::string& name, std::initializer_list<Parameter> inputs,
                         const std::string& result, Native invoke, Output output = Output::none) {
        expression::Function body;
        body.name = name;
        body.at = {sourceFile, line};
        body.output = result;
        for (const auto& [key, type] : inputs) {
            body.parameters.push_back({body.nodes.size(), false, type.empty()});
            body.nodes.push_back({body.at, key, expression::Kind::input, key, {}, type});
        }

        entries.emplace(name, Operation{std::move(body), invoke, output});
    };

    const Parameter text{"text", "String"};
    const Parameter delimiter{"delimiter", "String"};
    const Parameter search{"search", "String"};
    add(__LINE__, "S.string.split", {text, delimiter}, "+String", strings::split);
    add(__LINE__, "S.string.join", {{"items", "+String"}, delimiter}, "String", strings::join);
    add(__LINE__, "S.string.replace", {text, search, {"replacement", "String"}}, "String", strings::replace);
    add(__LINE__, "S.string.contains", {text, search}, "Boolean", strings::contains);
    add(__LINE__, "S.string.trim", {text}, "String", strings::trim);
    add(__LINE__, "S.string.length", {text}, "Integer", strings::length);
    add(__LINE__, "S.string.find", {text, search}, "Integer", strings::find);
    add(__LINE__, "S.string.upper", {text}, "String", strings::upper);
    add(__LINE__, "S.string.lower", {text}, "String", strings::lower);

    const Parameter items{"items", "+"};
    const Parameter item{"item", {}};
    const Parameter index{"index", "Integer"};
    add(__LINE__, "S.collection.first", {items}, {}, collections::first);
    add(__LINE__, "S.collection.last", {items}, {}, collections::last);
    add(__LINE__, "S.collection.at", {items, index}, {}, collections::at);
    add(__LINE__, "S.collection.reverse", {items}, "+", collections::reverse);
    add(__LINE__, "S.collection.sort", {items}, "+", collections::sort);
    add(__LINE__, "S.collection.unique", {items}, "+", collections::unique);
    add(__LINE__, "S.collection.append", {items, item}, "+", collections::append);
    add(__LINE__, "S.collection.slice", {items, index, {"count", "Integer"}}, "+", collections::slice);

    const Parameter number{"number", "Integer"};
    const Parameter other{"other", "Integer"};
    const Parameter numbers{"numbers", "+Integer"};
    add(__LINE__, "S.math.abs", {number}, "Integer", math::absolute);
    add(__LINE__, "S.math.min", {number, other}, "Integer", math::minimum);
    add(__LINE__, "S.math.max", {number, other}, "Integer", math::maximum);
    add(__LINE__, "S.math.clamp", {number, {"low", "Integer"}, {"high", "Integer"}}, "Integer", math::clamp);
    add(__LINE__, "S.math.round", {{"numerator", "Integer"}, {"denominator", "Integer"}}, "Integer", math::round);
    add(__LINE__, "S.math.sum", {numbers}, "Integer", math::sum);
    add(__LINE__, "S.math.average", {numbers}, "Integer", math::average);

    const Parameter value{"value", {}};
    add(__LINE__, "S.convert.string", {value}, "String", conversion::string);
    add(__LINE__, "S.convert.integer", {value}, "Integer", conversion::integer);
    add(__LINE__, "S.convert.boolean", {value}, "Boolean", conversion::boolean);

    const Parameter pattern{"pattern", "String"};
    add(__LINE__, "S.pattern.match", {text, pattern}, "Boolean", patterns::match);
    add(__LINE__, "S.pattern.matches", {text, pattern}, "+String", patterns::matches);
    add(__LINE__, "S.pattern.capture", {text, pattern}, "+String", patterns::capture);
    add(__LINE__, "S.pattern.substitute", {text, pattern, {"replacement", "String"}}, "String", patterns::substitute);

    add(__LINE__, "S.format", {{"template", "String"}, value}, "String", conversion::format);
    add(__LINE__, "S.print", {value}, {}, nullptr, Output::line);
    add(__LINE__, "S.write", {value}, {}, nullptr, Output::inlineText);
    return entries;
}

const Registry& operations() {
    static const Registry entries = build();
    return entries;
}

const Operation* find(const std::string& name) {
    if (!qualified(name)) return nullptr;

    const auto& entries = operations();
    const auto found = entries.find(canonical(name));
    return found == entries.end() ? nullptr : &found->second;
}

std::string signature(const Operation& operation) {
    const auto& body = operation.signature;
    auto result = body.name;
    for (const auto& parameter : body.parameters) {
        const auto& node = body.nodes[parameter.slot];
        result += " <" + node.text;
        if (!node.type.empty()) result += " : " + annotation(node.type);
        result += ">";
    }
    if (operation.invoke) result += " -> " + annotation(body.output);
    return result;
}

const std::map<std::string, NativeType>& declarations() {
    static const auto names = [] {
        std::map<std::string, NativeType> result;
        result["S"] = {{sourceFile, __LINE__}, "Strix standard library. Use S or ^Strix."};
        result["S.string"] = {{sourceFile, __LINE__}, "Operations on text and ordered strings."};
        result["S.collection"] = {{sourceFile, __LINE__}, "Ordered selection and transformation."};
        result["S.math"] = {{sourceFile, __LINE__}, "Checked integer arithmetic and aggregation."};
        result["S.convert"] = {{sourceFile, __LINE__}, "Explicit scalar conversions."};
        result["S.pattern"] = {{sourceFile, __LINE__}, "Regular expression matching and substitution."};
        for (const auto& [name, operation] : operations()) {
            result[name] = {operation.signature.at, signature(operation)};
        }
        return result;
    }();
    return names;
}

std::string describe(const std::string& name) {
    const auto key = canonical(name);
    const auto& names = declarations();
    const auto found = names.find(key);
    if (found == names.end()) return {};

    auto description = found->second.description + "\n";
    for (const auto& [member, operation] : operations()) {
        if (member.find(key + ".") == 0) description += signature(operation) + "\n";
    }
    return description;
}

} // namespace strix::library
