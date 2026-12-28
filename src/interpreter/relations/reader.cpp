// Traverse declared and supplied values in their original scope. A
// selected reference exposes the requirements of that declaration.
#include "interpreter/relations/reader.hpp"
#include "language/sequences/combine.hpp"
#include "language/values.hpp"

namespace strix::relations {

// Opening the key must discover the same values as spelling each key.
// A literal such as false or zero is as much a value as a participant.
void Reader::stored(Keys& keys, const Fields& fields) {
    for (const auto& [name, value] : fields) {
        keys.push_back(name);
    }
}

Keys Reader::keys(const Scalar& source) const {
    Keys keys;
    const auto* ref = std::get_if<Reference>(&source);
    if (!ref) return keys;

    if (view.provided(*ref)) view.provider().symbols.require(ref->name);
    else if (ref->layer != Layer::strix) view.symbols.require(ref->name);

    if (const auto* model = view.definition(*ref)) stored(keys, model->values);
    return keys;
}

void Reader::step(Points& next, const Scalar& source, const std::string& key, const InstanceId*) const {
    // An intermediate ordered field travels through the path as a nested
    // value. A missing key contributes no link, just like a missing field.
    if (const auto* rows = std::get_if<Nested>(&source)) {
        try {
            next.push_back(view.namedRow(rows->data->items, key));
        } catch (const MissingSubject&) {
            return;
        }
        return;
    }

    const auto* ref = std::get_if<Reference>(&source);
    if (ref && ref->selected) {
        for (const auto& row : contracts(*ref)) {
            if (row.path == key) next.push_back(row.target);
        }
        return;
    }

    const auto value = view.member(source, key, site);
    if (!value) return;

    if (const auto* scalar = std::get_if<Scalar>(&*value)) {
        next.push_back(*scalar);
    } else if (const auto* ids = std::get_if<InstanceList>(&*value)) {
        next.insert(next.end(), ids->begin(), ids->end());
    } else {
        const Source at{"<relationship>"};
        if (const auto* table = std::get_if<Table>(&*value)) {
            Ordered entries;
            for (const auto& [name, item] : *table) entries.push_back(sequence::pack(Ordered{name, item}, at));
            next.push_back(sequence::pack(entries, at));
        } else {
            auto entries = *value;
            normalizeSequence(entries, at);
            next.push_back(sequence::pack(entries, at));
        }
    }
}

Points Reader::follow(const Scalar& source, const Keys& path, const InstanceId* endpoint) const {
    Points current{source};
    for (const auto& key : path) {
        Points next;
        const auto* subject = &key == &path.back() ? endpoint : nullptr;
        for (const auto& point : current) step(next, point, key, subject);

        if (next.empty()) return {};
        current = std::move(next);
    }
    return current;
}

} // namespace strix::relations
