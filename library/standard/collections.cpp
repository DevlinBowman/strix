// Transform ordered inputs without changing their source or losing repeated identities.
#include "standard/operations.hpp"
#include "language/applications/value.hpp"
#include "language/sequences/combine.hpp"
#include "language/sequences/access.hpp"

#include <algorithm>
#include <set>
#include <tuple>

namespace strix::library::collections {

static const Ordered& sequence(const Arguments& args) {
    return std::get<Ordered>(args[0]);
}

Value first(const Arguments& args, const Source& at) {
    return strix::sequence::unpack(strix::sequence::element(sequence(args), 1, at));
}

Value last(const Arguments& args, const Source& at) {
    const auto& items = sequence(args);
    return strix::sequence::unpack(strix::sequence::element(items, items.size(), at));
}

Value at(const Arguments& args, const Source& source) {
    return strix::sequence::unpack(strix::sequence::element(sequence(args), integerValue(args[1]), source));
}

Value reverse(const Arguments& args, const Source&) {
    const auto& items = sequence(args);
    return Ordered(items.rbegin(), items.rend());
}

static bool less(const Scalar& a, const Scalar& b) {
    if (a.index() != b.index()) return a.index() < b.index();
    if (const auto* atom = std::get_if<Atom>(&a)) return atom->text < std::get<Atom>(b).text;
    if (const auto* value = std::get_if<Number>(&a)) return *value < std::get<Number>(b);
    if (const auto* flag = std::get_if<bool>(&a)) return *flag < std::get<bool>(b);
    if (const auto* word = std::get_if<std::string>(&a)) return *word < std::get<std::string>(b);
    if (const auto* ref = std::get_if<Reference>(&a)) return *ref < std::get<Reference>(b);
    if (const auto* event = std::get_if<RecordedAction>(&a)) return event->data.owner_before(std::get<RecordedAction>(b).data);
    if (const auto* request = std::get_if<Application>(&a)) {
        const auto& [x, left] = *request->data;
        const auto& [y, right] = *std::get<Application>(b).data;
        if (!(x == y)) return std::tie(x.name, x.actor, x.slot) < std::tie(y.name, y.actor, y.slot);

        const auto before = [](const auto& first, const auto& second) {
            if (!first || !second) return !first && second.has_value();
            return less(*first, *second);
        };
        return std::lexicographical_compare(left.begin(), left.end(), right.begin(), right.end(), before);
    }
    if (const auto* group = std::get_if<Nested>(&a)) {
        const auto& first = group->data->items;
        const auto& second = std::get<Nested>(b).data->items;
        return std::lexicographical_compare(first.begin(), first.end(), second.begin(), second.end(), less);
    }
    return std::get<InstanceId>(a) < std::get<InstanceId>(b);
}

Value sort(const Arguments& args, const Source& at) {
    auto items = sequence(args);
    for (const auto& item : items) {
        if (item.index() != items.front().index()) at.fail("S.collection.sort requires a common item type", "InvalidOperand", Phase::runtime);
    }

    std::stable_sort(items.begin(), items.end(), less);
    return items;
}

Value unique(const Arguments& args, const Source&) {
    std::set<Scalar, decltype(&less)> seen(less);
    Ordered result;
    for (const auto& item : sequence(args)) {
        if (seen.insert(item).second) result.push_back(item);
    }
    return result;
}

Value append(const Arguments& args, const Source& at) {
    const auto* item = std::get_if<Scalar>(&args[1]);
    if (!item) at.fail("S.collection.append expects a scalar item", "InvalidOperand", Phase::runtime);

    return strix::sequence::combine(args[0], args[1], at);
}

Value slice(const Arguments& args, const Source& at) {
    const auto& items = sequence(args);
    const auto index = integerValue(args[1]);
    const auto count = integerValue(args[2]);
    if (index < 1 || count < 0) at.fail("expected a positive index and a nonnegative count", "InvalidOperand", Phase::runtime);

    const auto start = static_cast<std::size_t>(index - 1);
    if (start > items.size()) at.fail("collection index out of range", "InvalidOperand", Phase::runtime);

    const auto size = std::min<std::size_t>(count, items.size() - start);
    return Ordered(items.begin() + start, items.begin() + start + size);
}

} // namespace strix::library::collections
