// Load the exact declarations used by an author at the prompt and check
// refusals by diagnostic type, independent of presentation.
#pragma once

#include "check.hpp"
#include "application/session/session.hpp"

namespace bootstrap {

using namespace strix;

inline void loadReaders(World& world, const std::string& root) {
    const auto base = root + "/tests/integration/bootstrap/";
    const auto policies = root + "/src/language/universe/policies.strix";
    session::load(world, readFiles({policies, base + "fields.strix", base + "roles.strix"}));
}

inline Value read(World& world, const std::string& text) {
    return world.answer(request(text));
}

inline void fails(World& world, const std::string& text, const std::string& type) {
    try {
        read(world, text);
    } catch (const Failure& failure) {
        const auto& actual = failure.diagnostic.type;
        check(actual == type, text + " gave " + actual + " instead of " + type + " (" + failure.what() + ")");
        return;
    }
    throw std::runtime_error("expected " + type + " from " + text);
}

} // namespace bootstrap
