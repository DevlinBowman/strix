// List linked names and signatures without selecting targets or evaluating a call.
#include "application/help/help.hpp"
#include "inspection/catalog.hpp"
#include "inspection/description/description.hpp"
#include "inspection/reports/report.hpp"

#include <algorithm>

namespace strix::help {
namespace {

std::string list(const std::string& label, const std::vector<std::string>& items, bool brief = false) {
    std::string result = label + " (" + std::to_string(items.size()) + ")\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (brief && i == 3) break;
        result += "    " + items[i] + "\n";
    }
    return result;
}

std::string action(const World& world, const std::string& name, const std::vector<Operation>& slots) {
    const auto& rules = world.rules();
    const auto* route = world.transfer(name);
    const bool callable = !route && rules.clauses.count(name);
    auto result = callable ? callSignature(rules, name) : name;

    std::string forms;
    for (const auto& op : slots) {
        if (op.name != name) continue;
        if (!forms.empty()) forms += " | ";
        forms += op.address();
        if (route) {
            if (route->pick == Transfer::Pick::chosen) forms += " <member>";
            if (!route->choice.empty()) forms += " <" + route->choice + ">";
        } else if (callable) {
            forms += " " + parameters(rules, name);
        }
    }
    if (!forms.empty()) result += "    " + forms;
    else if (route) result += " [no assigned slot]";
    else if (!callable) result += " [incomplete]";
    return result;
}

std::vector<std::string> actions(const World& world) {
    const auto slots = inspection::assignedOperations(world);
    std::vector<std::string> result;
    for (const auto& link : inspection::index(world, inspection::Section::actions)) {
        result.push_back(action(world, link.target.name, slots));
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::string> functions(const Rulebook& rules) {
    std::vector<std::string> result;
    for (const auto& [name, function] : rules.functions) result.push_back(callSignature(rules, name));
    return result;
}

std::vector<std::string> selectors(const World& world, bool filters) {
    const auto& rules = world.rules();
    std::vector<std::string> result;
    for (const auto& [name, entry] : rules.symbols.all()) {
        const bool include = filters ? rules.performs(name, strata::Effect::membership) && !rules.peerGroup(name)
                                     : rules.catalog.instantiable(name);
        if (!include) continue;

        result.push_back("^" + name + (entry.ready() ? "" : " [incomplete]"));
    }
    return result;
}

} // namespace

std::string worldTopic(const World& world, const std::string& topic) {
    const auto& rules = world.rules();
    if (topic == "actions") return list("Actions", actions(world));
    if (topic == "functions") return list("Functions", functions(rules));
    if (topic == "filters") return list("Filters and outcomes", selectors(world, true));
    if (topic == "definitions") return list("Data definitions", selectors(world, false));
    if (topic == "world") {
        return "Current World    Enter a command below to see its full list.\n\n" +
               list(":help actions", actions(world), true) +
               list(":help functions", functions(rules), true) +
               list(":help filters", selectors(world, true), true) +
               list(":help definitions", selectors(world, false), true) +
               "\nUse :help <name> for a declaration or ? <action> for eligible subjects.\n";
    }

    auto name = topic.substr(topic.find_first_of("@^") == 0 ? 1 : 0);
    if (!addressPath(name)) return {};
    if (name.find('.') != std::string::npos) {
        for (const auto& op : inspection::assignedOperations(world)) {
            if (op.address() == name) {
                name = op.name;
                break;
            }
        }
    }

    const auto* entry = rules.symbols.find(name);
    if (!entry || !entry->defined()) {
        if (world.address(name).kind != Address::Kind::instance) return {};

        return inspection::describe(world, "@" + name) + "\nSee :context " + name + " for live details.\n";
    }

    std::string result;
    if (rules.functions.count(name)) result = callSignature(rules, name) + "\n";
    if (world.transfer(name) || rules.performs(name, strata::Effect::update)) {
        result = action(world, name, inspection::assignedOperations(world)) + "\n";
    }
    if (!entry->ready()) result += rules.symbols.problem(name) + "\n";
    else result += inspection::describe(world, "@" + name);

    return result + "\nSee :context " + name + " for sources and requirements.\n";
}

} // namespace strix::help
