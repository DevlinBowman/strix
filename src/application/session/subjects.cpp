// Present typed interpreter results using the host's existing inspectors and input history.
#include "inspection/reports/inspect.hpp"
#include "application/session/commands.hpp"
#include "inspection/reports/evidence.hpp"
#include "application/session/session.hpp"

#include <sstream>

namespace strix {

static void property(std::ostream& out, const World& world, const InstanceId& id,
                     const std::string& name) {
    const auto selected = world.state(name, id);
    if (!selected.empty()) out << "    " << inspection::stateBinding(world.rules(), selected) << '\n';
    else out << "(none)\n";
}

static void display(std::ostream& out, const World& world, const ShowInstance& show,
                    const session::InstanceView& view) {
    const auto& [id, path] = view;
    if (path.empty()) showLive(out, world, show, id);
    else if (const auto* zone = world.zones().find(id, path)) showCollection(out, world, *zone);
    else if (world.rules().peerGroup(path) && !world.instance(id).fields.count(path)) {
        property(out, world, id, path);
    } else {
        inspectField(out, world, id, path);
    }
}

static void display(std::ostream& out, const World& world, const ShowInstance& show,
                    const session::Answer& answer, InputRecord* record) {
    const auto& call = answer.trace;
    if (record && !call.function.empty()) {
        record->observed(world.rules().functions.at(call.function), call.arguments, call.result);
    }

    if (answer.expand) {
        const auto& ids = std::get<InstanceList>(answer.value);
        if (ids.empty()) out << "(none)\n";
        for (const auto& id : ids) showLive(out, world, show, id);
    } else if (const auto* item = std::get_if<Scalar>(&answer.value)) {
        printResult(out, *item);
    } else {
        printField(out, answer.path, answer.value, false, {});
    }
}

Report submitInput(World& world, const ShowInstance& show, const std::string& text,
                   Execution mode, InputRecord* record) {
    const auto routed = [&](const Operation& operation) {
        if (record) record->append({routeText(operation)});
    };
    const auto result = session::submit(world, text, mode, {}, routed);

    std::ostringstream out;
    if (const auto* message = std::get_if<std::string>(&result)) {
        return {*message};
    } else if (const auto* answer = std::get_if<session::Answer>(&result)) {
        display(out, world, show, *answer, record);
    } else if (const auto* reference = std::get_if<session::ReferenceView>(&result)) {
        const auto& [name, id] = *reference;
        if (!id) inspectReference(out, world, show, name);
        else if (world.rules().peerGroup(name)) property(out, world, *id, name);
        else return trace(world.eligibility(name, *id));
    } else if (const auto* view = std::get_if<session::InstanceView>(&result)) {
        display(out, world, show, *view);
    } else if (const auto* paths = std::get_if<session::Paths>(&result)) {
        out << "[" << paths->size() << "]";
        for (const auto& path : *paths) out << " @" << path;
        out << '\n';
    } else if (const auto* outputs = std::get_if<session::Outputs>(&result)) {
        for (const auto& item : *outputs) printOutput(out, item.value, item.newline);
    } else {
        const auto& effects = std::get<session::Effects>(result);
        if (effects.empty()) out << "(none)\n";
        for (const auto& effect : effects) showEffect(out, world, show, effect, record);
    }
    return {out.str()};
}

} // namespace strix
