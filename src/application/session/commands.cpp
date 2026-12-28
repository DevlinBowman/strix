// Route host commands and authored requests to the same live World.
#include "application/session/commands.hpp"
#include "application/help/help.hpp"
#include "application/session/session.hpp"
#include "inspection/description/description.hpp"
#include "inspection/reports/inspect.hpp"
#include "inspection/reports/evidence.hpp"

#include <sstream>
#include <stdexcept>

namespace strix {

void commands(std::ostream& out, const World& world) {
    const auto& rules = world.rules();
    for (const auto& [name, function] : rules.functions) {
        out << callSignature(rules, name) << '\n';
    }

    for (const auto& [name, body] : rules.clauses) {
        if (rules.performs(name, strata::Effect::update)) out << callSignature(rules, name) << '\n';
    }
}

Report command(World& world, const ShowInstance& show, const std::string& line, InputRecord* record) {
    std::ostringstream out;
    std::istringstream input(line);
    std::string verb, name, extra;
    if (!(input >> verb)) return {};

    if (verb == ":help") {
        std::getline(input >> std::ws, name);
        return {help::lookup(name, &world)};
    }

    if (verb == ":describe") {
        std::getline(input >> std::ws, name);
        return {inspection::describe(world, name)};
    }

    if (verb == ":load") {
        if (!std::getline(input >> std::ws, name)) throw std::runtime_error("expected :load <file>");

        const auto loaded = session::load(world, readFiles({name}));
        for (const auto& item : loaded.outputs) printOutput(out, item.value, item.newline);
        if (!loaded.extended) return {out.str()};

        issues(out, world);
        commands(out, world);
        return {out.str()};
    }

    if (verb == ":preview") {
        std::getline(input >> std::ws, name);
        return submitInput(world, show, name, Execution::preview, record);
    }

    input >> name;
    if (verb == ":context") {
        std::string subject;
        input >> subject;
        if (name.empty() || input >> extra) throw std::runtime_error("expected :context <address> [subject]");

        return inspectContext(world, show, name, subject);
    } else if (verb == ":state" && name.empty()) {
        for (const auto& [id, object] : world.instances()) {
            inspect(out, id, object);
            showZones(out, world, id, true);
        }
    } else if (verb == ":relations") {
        if (name.empty() || input >> extra) throw std::runtime_error("expected :relations <id>");
        showRelations(out, world, subjectId(world, name));
    } else if (verb == ":issues" && name.empty()) {
        issues(out, world);
    } else if (verb == ":new" && (name.empty() || input >> extra)) {
        if (record) record->failed = true;
        out << "expected an action and instance, or ? <selector>\n";
    } else if (verb == ":new") {
        showLive(out, world, show, world.create(name));
    } else {
        if (verb == "describe" && symbol(name) && !(input >> extra) &&
            world.address(verb).kind == Address::Kind::unresolved) {
            throw std::runtime_error("To inspect " + name + ", use :describe " + name);
        }
        return submitInput(world, show, line, Execution::apply, record);
    }

    return {out.str()};
}

} // namespace strix
