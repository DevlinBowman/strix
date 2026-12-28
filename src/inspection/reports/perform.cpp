// Render a completed invocation from its recorded effects without parsing or replaying its inputs.
#include "inspection/reports/inspect.hpp"
#include "inspection/reports/evidence.hpp"

#include <sstream>

namespace strix {

std::string routeText(const Operation& operation) {
    return operation.address() + " : @" + operation.name + "\n";
}

void movementWrites(std::ostream& out, const Movement& movement) {
    for (const auto& write : movement.writes) {
        out << "    @" << write.subject.name << "." << write.field << " : ";
        printScalar(out, write.before);
        out << " -> ";
        printScalar(out, write.value);
        out << '\n';
    }
    if (!movement.withinZone()) showZone(out, movement.source);
    showZone(out, movement.destination);
}

// Read the recorded children in order, including unsuccessful choices.
// A saved preview must remain explainable after play has continued.
void steps(std::ostream& out, const Composition& composition) {
    for (const auto& step : composition.attempts) {
        out << "        " << step.row << "  " << spelling(step.request) << '\n';
        if (const auto* refusal = std::get_if<Diagnostic>(&step.outcome)) {
            out << "            " << refusal->detail << '\n';
            continue;
        }

        const auto& effect = std::get<Invocation>(step.outcome).result.effect;
        std::ostringstream row;
        if (const auto* move = std::get_if<Movement>(&effect)) movementWrites(row, *move);
        else if (const auto* proposal = std::get_if<Preview>(&effect)) preview(row, *proposal);
        else inspect(row, std::get<Change>(effect));

        std::istringstream lines(row.str());
        std::string line;
        while (std::getline(lines, line)) out << "            " << line << '\n';
    }
}

void showEffect(std::ostream& out, const World& world, const ShowInstance& show,
                const Invocation& invocation, InputRecord* record) {
    const bool batch = invocation.iterated;
    const auto& result = invocation.result;
    const auto& values = invocation.arguments;
    if (!result.slot.empty()) {
        const auto route = routeText({result.operation.name, result.actor, result.slot});
        if (batch && record) record->append({route});
        out << route;
    }

    if (const auto* move = std::get_if<Movement>(&result.effect)) {
        std::ostringstream effect;
        effect << "    " << instanceHead(move->member, world.instance(move->member).definition);
        effect << " : " << move->source.name;
        if (!move->withinZone()) effect << " -> " << move->destination.name;
        if (move->withinZone() && !values.empty()) {
            effect << " ";
            const auto* id = std::get_if<InstanceId>(&values.front());
            const auto* route = world.transfer(result.operation.name);
            if (id && route && !route->choice.empty()) effect << id->name;
            else printScalar(effect, values.front());
        }
        effect << '\n';
        movementWrites(effect, *move);

        if (record) record->append({effect.str()});
        out << effect.str();
    } else if (const auto* proposed = std::get_if<Preview>(&result.effect)) {
        if (record) record->previewed(*proposed);
        preview(out, *proposed);
    } else {
        const auto& change = std::get<Change>(result.effect);
        if (record) record->applied(change);
        if (batch || !result.slot.empty() || !values.empty() || change.composition) inspect(out, change);
        if (!batch && result.slot.empty()) showLive(out, world, show, change.admission.subject);
    }
}

} // namespace strix
