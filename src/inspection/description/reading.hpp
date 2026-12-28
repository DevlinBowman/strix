// Compose phrases from authored bindings and their linked expressions without evaluating the World.
#pragma once

#include "inspection/description/description.hpp"

namespace strix::inspection::reading {

using Words = std::vector<std::string>;
using expression::Function;
using expression::Slot;
using expression::Kind;

const Annotation* note(const Annotations& notes, const std::string& name);
std::string contexts(const std::string& mark);
std::string opening(const World& world, const std::string& name);
std::string named(const World& world, const std::string& name, bool addressed);
std::string alternatives(const World& world, const std::string& name, bool addressed,
                         const std::string& model = {});
std::string project(const Request& query, const std::string& source);
std::string action(const Rulebook& rules, const std::string& verb, const std::string& arguments);
std::string say(const std::string& name, const Words& values = {});
std::string binary(const std::string& op, const Words& operands);
std::string contract(const Annotations& notes, const std::string& value, const std::string& fallback);
std::string join(const Words& items, const std::string& separator = ", ");
std::string ordered(const Words& items);
std::string phrase(const Function& body, Slot slot);
std::string expressionSentence(const World& world, const std::string& text);
std::string expressionText(const World& world, const std::string& text, bool predicate = false, bool* usesSubject = nullptr);
std::string question(const World& world, const std::string& text);
std::string relationship(const Binding& link, bool asking);
std::string signature(const Declaration& item);
std::string parameter(const Binding& field, const Rulebook& rules);

struct Writer {
    const Rulebook& rules;
    std::string text;
    const Binding* only = nullptr;

    void line(int depth, const std::string& value);
    void notes(int depth, const Annotations& entries);
    void data(const Binding& field, bool instance);
    void statement(const Binding& field);
    void declaration(const Declaration& item, const Functions& functions);
    void function(const Declaration& item, const Function& body);
    void rule(const Declaration& item, const strata::Role& role);
};

} // namespace strix::inspection::reading
