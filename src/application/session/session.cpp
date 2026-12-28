// Interpret source through the file reader and resolve free requests against the current session.
#include "application/session/requests.hpp"
#include "frontend/source/input.hpp"
#include "standard/library.hpp"

namespace strix::session {

// Stage the source and its output together so failed output cannot publish an extension.
Loaded load(World& world, Document source) {
    auto statements = takeOutput(source);
    if (source.empty()) return {output(world, statements), false};
    if (statements.empty()) {
        world.extend(std::move(source));
        return {{}, true};
    }

    World staged = world;
    staged.extend(std::move(source));
    auto result = output(staged, statements);
    world = std::move(staged);
    return {std::move(result), true};
}

static Result install(World& world, Document source, const std::string& text) {
    // A single interactive assignment can replace a session binding.
    if (source.size() == 1 && source.front().openingBindings && source.front().bindings.size() == 1) {
        auto& field = source.front().bindings.front();
        if (!library::output(field.key) && field.annotations.empty()) {
            field.at = {"<input>"};
            world.bind(field);
            return text + "\n";
        }
    }

    auto result = load(world, std::move(source));
    if (result.extended && result.outputs.empty()) return text + "\n";
    return std::move(result.outputs);
}

Result submit(World& world, const std::string& text, Execution mode, const Providers& providers,
              const RouteObserver& routed) {
    auto input = readInput(text, providers);
    if (auto* source = std::get_if<Document>(&input)) {
        if (mode == Execution::preview) throw std::runtime_error("expected an action to preview");
        return install(world, std::move(*source), text);
    }

    const auto& entry = std::get<Binding>(input);
    if (mode == Execution::apply) {
        if (auto result = inspectInput(world, entry)) return std::move(*result);
    }

    auto query = request(entry.value, entry.at);
    if (auto effects = execute(world, query, entry, mode, routed)) return std::move(*effects);
    if (mode == Execution::preview) throw std::runtime_error("expected an action to preview");

    Answer result;
    result.path = query.path;
    result.value = world.answer(query, &result.trace);
    result.expand = std::holds_alternative<InstanceList>(result.value) && !query.selector.empty() &&
                    query.path == "? " + query.selector && query.predicates.empty() && query.projection.empty();
    return result;
}

} // namespace strix::session
