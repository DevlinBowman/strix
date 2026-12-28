// Make both successful results and precise refusal reasons observable in release builds.
#pragma once

#include "frontend/read.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>

// Native and structural checks use the same duel rules without the card host.
inline strix::Document duelFixture(const std::string& root) {
    return strix::readFiles({root + "/tests/fixtures/duel/players.strix", root + "/tests/fixtures/duel/duel.strix"});
}

inline void check(bool passed, const std::string& message) {
    if (!passed) throw std::runtime_error(message);
}

template<class Run>
void rejects(Run run, const std::string& reason) {
    try {
        run();
    } catch (const std::runtime_error& error) {
        check(error.what() == reason, "expected '" + reason + "', got '" + error.what() + "'");
        return;
    }
    throw std::runtime_error("expected refusal: " + reason);
}

inline strix::Document parse(const std::string& text, const std::string& path = "test") {
    std::istringstream input(text);
    return strix::read(input, path);
}

template<class Run>
int verify(Run run) {
    try {
        run();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
