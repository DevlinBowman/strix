// Resolve each operand against the current World, including the staged World of an iterator.
#include "runtime/subjects/invoke.hpp"
#include "runtime/subjects/batch.hpp"
#include "frontend/expressions/parse.hpp"
#include "language/values.hpp"
#include "runtime/operations/application.hpp"

namespace strix {

InstanceId subjectId(const World& world, const std::string& name) {
    if (symbol(name) && (world.instances().count({name}) || world.address(name).kind == Address::Kind::unresolved)) {
        return {name};
    }

    const auto value = world.evaluateValue({{"<input>"}, "->", name, {}});
    const auto* item = std::get_if<Scalar>(&value);
    const auto* id = item ? std::get_if<InstanceId>(item) : nullptr;
    if (!id) throw runtimeFailure("InvalidOperand", "expected an instance at " + name, name);

    return *id;
}

static Scalar argument(const World& world, const std::string& text, const std::string& type,
                       const Source& at, const Scalar* current) {
    if (type == "Atom" && identifier(text) && !world.bound(text)) return Atom{text};

    const auto value = world.evaluateValue({at, "->", text, {}}, nullptr, current);
    if (const auto* item = std::get_if<Scalar>(&value)) return *item;
    at.fail("expected a scalar for " + text, "InvalidOperand", Phase::runtime);
}

static std::vector<Scalar> inputs(const World& world, const std::string& name,
                                  const std::vector<std::string>& words, std::size_t first,
                                  const Source& at, const Scalar* current) {
    if (first == words.size()) return {};

    const auto* route = world.transfer(name);
    if (route && !route->choice.empty()) {
        if (words.size() != first + 1) at.fail("expected one choice");
        const auto value = argument(world, words[first], "Atom", at, current);
        if (const auto* literal = std::get_if<Atom>(&value)) {
            if (route->choices) return {value};
            return {InstanceId{literal->text}};
        }

        const auto* id = std::get_if<InstanceId>(&value);
        if (!id || !world.matches(route->choice, *id)) {
            throw runtimeFailure("IncompatibleType", "expected a " + route->choice, name);
        }
        return {value};
    }

    const auto& rules = world.rules();
    if (!rules.performs(name, strata::Effect::update)) at.fail(name + " takes no further inputs");
    const auto& body = rules.clauses.at(name);

    std::vector<Scalar> values;
    for (auto i = first; i < words.size(); ++i) {
        const auto index = values.size() + 1;
        std::string type;
        if (index < body.parameters.size()) type = body.nodes[body.parameters[index].slot].type;
        values.push_back(argument(world, words[i], type, at, current));
    }
    return values;
}

static ActionRequest fromText(const World& world, const Operation& action, const std::vector<std::string>& words,
                              const Source& at, const Scalar* current = nullptr) {
    const auto* member = current ? std::get_if<InstanceId>(current) : nullptr;
    const auto step = member ? routeFor(world, action, *member) : action;
    const auto& [name, actor, slot] = step;
    std::optional<InstanceId> target;
    std::size_t first = 0;
    if (member) {
        target = *member;
        if (!words.empty() && words.front() == "_") ++first;
    } else {
        if (current && slot.empty() && world.transfer(name)) at.fail("choose an actor for " + name);
        if (!words.empty()) target = subjectId(world, words[first++]);
    }

    ActionRequest input{step, target, inputs(world, name, words, first, at, current)};
    if (slot.empty() && !target) at.fail(name + " needs a target", "InvalidArity", Phase::runtime);
    return input;
}

// Ordinary expressions fall through. A call on a missing actor slot reports the actual assignment error.
static std::optional<Operation> resolveAction(const World& world, const Binding& entry, bool direct) {
    const auto name = entry.value.substr(0, entry.value.find_first_of(" \t"));
    if (auto action = iteratorAction(world, name)) return action;
    if (!direct || !symbol(name) || name.find('.') == std::string::npos) return {};

    const auto path = world.address(name);
    if (path.kind != Address::Kind::instance || path.fields.size() != 1) return {};

    const auto words = expression::tokens(entry.value, entry.at);
    if (words.size() < 2 || !expression::argumentStart(words[1])) return {};
    return operation(world, name);
}

std::optional<std::vector<Invocation>> execute(World& world, Request& query, const Binding& entry,
                                               Execution mode, const RouteObserver& routed) {
    const bool batch = !query.predicates.empty();
    if (batch && query.predicates.back().key != ">>") return {};
    if (!batch && !query.projection.empty()) return {};

    const auto& source = batch ? query.predicates.back() : entry;
    const auto command = expression::execution(source.value, source.at);
    const auto action = command ? std::nullopt : resolveAction(world, source, !batch);
    std::vector<Invocation> results;
    const auto perform = [&](const ActionRequest& input) {
        if (routed && !input.operation.slot.empty()) routed(input.operation);
        if (mode == Execution::preview) return world.preview(input);
        return command ? world.apply(input, command->result) : world.apply(input);
    };

    if (!action) {
        if (batch || (!command && mode != Execution::preview)) return {};
        if (!command && !query.computation && !world.bound(query.path)) return {};
        if (command && !command->result.empty() && mode == Execution::preview) {
            source.at.fail("only execution can retain a result", "InvalidOperand", Phase::runtime);
        }

        const auto value = world.evaluateValue(command ? command->operand : source);
        const auto input = actions::complete(world, specified(value, source.at), source.at);
        results.push_back(perform(input));
        return results;
    }

    auto arguments = source;
    arguments.value.erase(0, arguments.value.find_first_of(" \t"));
    const auto words = expression::operands(arguments, world.rules().symbols);
    if (!batch) {
        const auto input = fromText(world, *action, words, arguments.at);
        results.push_back(perform(input));
        return results;
    }

    // Parse once. Resolve the operands anew after each preceding change in the staged World.
    query.predicates.pop_back();
    Batch::each(world, query, mode, [&](Batch& staged, const Scalar& item) {
        const auto input = fromText(staged.state, *action, words, arguments.at, &item);
        results.push_back(staged.step(input));
        results.back().iterated = true;
    });
    return results;
}

} // namespace strix
