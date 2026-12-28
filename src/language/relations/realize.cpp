// Realize live links alongside ordinary field values. Both source and host
// requests check the same inherited contracts before publishing an instance.
#include "language/values.hpp"

#include <algorithm>

namespace strix {
namespace {

void connect(Fields& result, const Binding& field, const InstanceId& id, bool many,
             const Source* first) {
    if (!first) {
        result.insert_or_assign(field.key, Scalar{id});
        return;
    }

    auto& current = result.at(field.key);
    if (const auto* value = std::get_if<Scalar>(&current)) {
        if (*value == Scalar{id}) return;
        const auto* old = std::get_if<InstanceId>(value);
        if (!many || !old) {
            field.at.fail("conflicting " + field.key + ", first at " + first->location(), "Contradiction", Phase::runtime);
        }
        current = InstanceList{*old, id};
        return;
    }

    auto& ids = std::get<InstanceList>(current);
    if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
}

} // namespace

Fields Catalog::realize(const Declaration& request, const LiveType& lookup) const try {
    if (!request.instance) request.at.fail("expected ; instance");
    if (!instantiable(request.parent)) request.at.fail("unknown definition ^" + request.parent);

    const auto& model = definition(request.parent);
    Fields result = model.values;
    std::map<std::string, Source> supplied;
    for (const auto& binding : request.bindings) {
        const auto& key = binding.key;
        if (!identifier(key)) binding.at.fail("invalid field " + key);
        const auto found = model.schema.find(key);
        const auto* field = found == model.schema.end() ? nullptr : &found->second;
        const bool arrow = !binding.arrow.empty();
        if (!field && !arrow) binding.at.fail("unknown field " + key);
        if (!field && provided.count(key)) binding.at.fail(key + " is supplied by the runtime");

        const auto [prior, added] = supplied.emplace(key, binding.at);
        const auto& text = binding.value;
        const bool address = text.find('@') == 0;
        const auto name = address ? text.substr(1) : text;
        const bool typed = field && !field->ordered && !primitive(field->type) && field->keyType.empty();
        if (field && field->ordered != binding.ordered) binding.at.fail("ordered field mismatch for " + key);
        if (arrow && field && !typed) binding.at.fail("expected a relationship at " + key);

        if (binding.ordered) {
            if (!added) binding.at.fail("duplicate field " + key);
            const auto liveType = [&](const std::string& target) {
                auto type = lookup ? lookup(target) : std::string{};
                if (type.empty() && individuals.count(target)) type = individuals.at(target);
                return type;
            };
            result.insert_or_assign(key, orderedValues(*this, binding, field->type, liveType));
        } else if (arrow || (typed && (binding.live || field->live || !address))) {
            auto type = lookup ? lookup(name) : std::string{};
            if (type.empty() && individuals.count(name)) type = individuals.at(name);
            if (type.empty()) binding.at.fail("unknown instance " + name + " at " + key);
            if (field && !is(type, field->type)) {
                binding.at.fail("@" + name + " does not satisfy ^" + field->type);
            }

            connect(result, binding, {name}, !field || field->many, added ? nullptr : &prior->second);
        } else {
            if (!added) binding.at.fail("duplicate field " + key);
            result.insert_or_assign(key, fieldValue(*this, *field, binding));
        }
    }

    const auto& subject = request.name == "_" ? request.parent : request.name;
    requireFields(model, result, subject, request.at);
    return result;
} catch (Failure& failure) {
    auto& finding = failure.diagnostic;
    finding.phase = Phase::runtime;
    finding.subject = request.identity();
    finding.origin.path = request.identity();
    for (const auto& field : request.bindings) {
        if (field.at.line == finding.origin.at.line && field.at.file == finding.origin.at.file) {
            finding.origin.path += "." + field.key;
            break;
        }
    }
    throw;
}

} // namespace strix
