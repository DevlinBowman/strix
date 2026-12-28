// Describe inferred function contracts and callable signatures for the terminal.
#include "inspection/reports/inspect.hpp"
#include "inspection/reports/report.hpp"
#include "standard/library.hpp"

#include <ostream>
#include <set>

namespace strix {

std::string parameters(const Rulebook& rules, const std::string& name) {
    const bool function = rules.functions.count(name);
    const auto& body = function ? rules.functions.at(name) : rules.clauses.at(name);
    std::string result;
    if (!function) {
        for (const auto& target : rules.selectors(name)) {
            if (!result.empty()) result += " | ";
            result += target;
        }
        result = "<" + result + ">";
    }

    for (std::size_t i = function ? 0 : 1; i < body.parameters.size(); ++i) {
        const auto& input = body.parameters[i];
        if (!result.empty()) result += " ";
        result += input.live ? "<; " : "<";
        result += body.nodes[input.slot].text + ">";
    }
    return result;
}

std::string callSignature(const Rulebook& rules, const std::string& name) {
    auto line = name;
    const auto inputs = parameters(rules, name);
    if (!inputs.empty()) line += " " + inputs;
    if (!rules.symbols.problem(name).empty()) line += " [incomplete]";
    return line;
}

void signature(std::ostream& out, const expression::Function& function, bool openResult,
               const Rulebook* rules) {
    bool inferred = false;
    for (const auto& input : function.parameters) {
        const auto& node = function.nodes[input.slot];
        if (!input.open || node.type.empty()) continue;
        if (!inferred) out << "    Inferred\n";
        inferred = true;
        out << "        " << (input.live ? "; " : "") << node.text << " : " << library::annotation(node.type) << '\n';
    }
    if (openResult && !function.output.empty()) {
        if (!inferred) out << "    Inferred\n";
        out << "        -> " << library::annotation(function.output) << '\n';
    }

    bool requirements = false;
    for (const auto& input : function.parameters) {
        if (!rules || input.membership.empty() || !rules->symbols.find(input.membership)->ready()) continue;
        if (!requirements) out << "    Requires\n";
        requirements = true;

        const auto& node = function.nodes[input.slot];
        out << "        " << node.text << " : ^" << input.membership << '\n';
        const auto types = rules->lineage(input.membership);
        for (std::size_t i = 1; i < types.size(); ++i) out << "            ^" << types[i] << '\n';
    }

    std::set<std::string> seen;
    for (const auto& node : function.nodes) {
        if (node.kind != expression::Kind::field) continue;
        const auto path = function.fieldPath(node);
        if (!seen.insert(path).second) continue;
        if (!requirements && seen.size() == 1) out << "    Requires\n";
        out << "        " << path << " : " << library::annotation(node.type) << '\n';
    }
}

} // namespace strix
