// Emphasize the same trace rows as the browser when the prompt is on a
// terminal. Redirected output remains plain Strix text.
#include "terminal/output.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace strix {

static bool interactive() {
#ifdef _WIN32
    return false;
#else
    const auto* term = std::getenv("TERM");
    return isatty(STDOUT_FILENO) && !std::getenv("NO_COLOR") && (!term || std::string(term) != "dumb");
#endif
}

static const char* style(Emphasis emphasis) {
    switch (emphasis) {
    case Emphasis::failure: return "\033[1;31m";
    case Emphasis::dependency:
    case Emphasis::observed: return "\033[1;36m";
    case Emphasis::passed: return "\033[32m";
    case Emphasis::skipped: return "\033[2m";
    case Emphasis::plain: return "";
    }
    return "";
}

void printReport(const Report& report) {
    if (report.lines.empty() || !interactive()) {
        std::cout << report.text;
        return;
    }

    std::istringstream in(report.text);
    std::string line;
    int index = 0;
    while (std::getline(in, line)) {
        const auto* prefix = style(report.emphasis(index++));
        std::cout << prefix << line;
        if (*prefix) std::cout << "\033[0m";
        std::cout << '\n';
    }
}

} // namespace strix
