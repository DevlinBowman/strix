// Bind by retaining the path or by completing it once. Flatten aliases at
// binding time so a later choice never redirects an earlier named subject.
#include "runtime/world.hpp"
#include "language/values.hpp"
#include "frontend/expressions/parse.hpp"
#include "language/sequences/access.hpp"
#include "language/sequences/combine.hpp"

namespace strix {

bool World::bound(const std::string& path) const {
    return !names.empty() && addressPath(path) && address(path).kind == Address::Kind::local;
}

void World::checkName(const std::string& name) const {
    if (!identifier(name) || primitive(name) || name == "true" || name == "false" || name == "S") {
        throw runtimeFailure("InvalidDeclaration", "invalid binding " + name);
    }
    const auto kind = address(name).kind;
    if (kind != Address::Kind::local && kind != Address::Kind::unresolved) {
        throw runtimeFailure("InvalidDeclaration", "cannot shadow " + name, name);
    }
}

void World::bind(const std::string& name, const Request& input) {
    checkName(name);
    names.insert_or_assign(name, prepare(input));
}

void World::bind(const std::string& name, Derivation read) {
    checkName(name);
    if (!read) throw runtimeFailure("InvalidDeclaration", "missing calculation for " + name, name);

    names.insert_or_assign(name, Subject{std::move(read)});
}

void World::bind(const Binding& entry) {
    if (!entry.ordered && (entry.original.empty() || expression::tokens(entry.value, entry.at).size() != 1)) {
        bind(entry.key, request(entry.value, entry.at));
        return;
    }

    checkName(entry.key);
    const auto lookup = [&](const std::string& name) {
        return instance({name}).definition;
    };
    const auto& catalog = book->catalog;
    Value value;
    if (entry.ordered) {
        Ordered items;
        for (const auto& row : entry.entries) {
            const auto& text = row.value;
            const auto path = text.front() == '@' ? text.substr(1) : text;
            const auto words = expression::tokens(text, row.at);
            const bool member = addressPath(path) && !address(path).fields.empty();
            if (words.size() > 1 || member || bound(path) || book->functions.count(text)) {
                items.push_back(sequence::pack(evaluateValue(row), row.at));
            } else {
                items.push_back(orderedItem(catalog, row, {}, lookup));
            }
        }
        sequence::validate(items, entry.at);
        value = std::move(items);
    } else {
        const auto type = literalType(entry.value);
        if (type.empty()) entry.at.fail("expected a captured scalar", "InvalidOperand", Phase::runtime);
        value = scalar(catalog, type, entry.value, entry.at);
    }

    names.insert_or_assign(entry.key, Subject{std::move(value)});
}

Value World::answer(const Request& input, CallTrace* trace) {
    auto immediate = input;
    immediate.capture = true;
    const auto subject = prepare(immediate, false, trace);
    return locate(subject, input.path).contents(input.path);
}

Number World::count(const Value& value, const Source& at) const {
    const auto* item = std::get_if<Scalar>(&value);
    const auto* id = item ? std::get_if<InstanceId>(item) : nullptr;
    if (id && locations.all().count(*id)) return sequence::length(locations.all().at(*id).members, at);
    return sequence::length(value, at);
}

Subject World::prepare(const Request& input, bool iterate, CallTrace* trace) {
    if (input.path.empty()) throw runtimeFailure("InvalidAddress", "expected a subject");

    // A count consumes the answer, independently of how it was obtained or named.
    if (input.projection == "count") {
        auto source = input;
        source.projection.clear();
        return {Value{Scalar{count(answer(source, trace), {"<request>"})}}};
    }

    if (input.question) return ask(question(*input.question), input, iterate);

    const bool inquiry = !input.selector.empty() && input.path == "? " + input.selector && bound(input.selector);
    if (input.computation || inquiry || (!input.addressed && book->functions.count(input.path))) {
        const auto body = input.computation.value_or(Binding{{"<input>"}, "->", input.path, {}});
        auto plan = computation(body);
        auto value = compute(plan, trace);
        Derivation read;
        if (!iterate && !input.capture && input.projection.empty() && plan.followsWorld()) {
            read = [plan = std::move(plan)](const World& state) { return state.compute(plan); };
            if (input.predicates.empty()) return {std::move(read)};
        }
        if (sequenceValue(value)) return sequenceRequest(std::move(value), input, std::move(read));
        if (iterate || !input.predicates.empty()) body.at.fail("expected a collection before >>", "InvalidOperand", Phase::runtime);

        if (input.projection.empty()) return {std::move(value)};
        return {evaluation().projectValue(input, {Atom{input.path}, {}, std::move(value)})};
    }

    if (input.range) {
        const auto lookup = [&](const std::string& path, const Source& at) {
            const auto value = resolve(path).contents(path);
            const auto* item = std::get_if<Scalar>(&value);
            const auto* bound = item ? std::get_if<Number>(item) : nullptr;
            if (!bound) at.fail("expected an integer at @" + path, "InvalidOperand", Phase::runtime);
            return *bound;
        };
        return sequenceRequest(enumerate(*input.range, lookup), input);
    }

    if (!input.selector.empty()) return populationRequest({input.selector}, input);

    const auto path = address(input.path);
    if (path.kind == Address::Kind::local && path.fields.empty()) {
        const auto& subject = names.at(path.root);
        if (subject.fields.empty()) {
            if (const auto* group = std::get_if<Population>(&subject.root)) return populationRequest(*group, input);
            if (const auto* query = std::get_if<Question>(&subject.root)) return ask(*query, input, iterate);
        }
    }

    if (iterate || !input.predicates.empty() || input.projection == "lowest" || input.projection == "random") {
        const auto source = identify(path);
        const auto location = locate(source, input.path);
        auto value = location.contents(input.path);
        if (sequenceValue(value)) {
            Derivation read;
            if (!iterate && !input.capture && std::holds_alternative<Derivation>(source.root)) read = reader(input.path);
            return sequenceRequest(std::move(value), input, std::move(read));
        }

        const auto* scalar = std::get_if<Scalar>(&value);
        const auto* id = scalar ? std::get_if<InstanceId>(scalar) : nullptr;
        if (!id || !locations.all().count(*id)) throw runtimeFailure("InvalidOperand", "expected a population at " + input.path, input.path);

        return populationRequest({instance(*id).definition, *id}, input);
    }
    if (input.capture || !input.projection.empty()) return {projectSubject(input)};
    if (path.kind == Address::Kind::unresolved) throw runtimeFailure("Undefined", "unknown subject " + input.path, input.path);

    auto bound = identify(path);
    locate(bound, input.path).contents(input.path);
    return bound;
}

void World::bindOpening(const std::vector<Binding>& bindings) {
    for (const auto& entry : bindings) {
        try {
            if (names.count(entry.key)) throw runtimeFailure("InvalidDeclaration", "duplicate binding " + entry.key, entry.key);
            bind(entry);
        } catch (Failure& error) {
            auto& finding = error.diagnostic;
            if (finding.origin.at.file.empty()) finding.origin.at = entry.at;
            if (finding.origin.path.empty()) finding.origin.path = entry.key;
            throw Failure(std::move(finding), entry.at.location() + ": " + error.what());
        } catch (const std::runtime_error& error) {
            entry.at.fail(error.what(), "InvalidOperand", Phase::runtime);
        }
    }
}

} // namespace strix
