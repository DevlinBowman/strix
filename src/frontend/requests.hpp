// Read the same subject requests in opening bindings and interactive input.
#pragma once

#include "language/ranges/range.hpp"

namespace strix {

struct Request {
    std::string path;
    std::string projection;
    std::string argument;
    bool capture = false;
    std::vector<Binding> predicates = {};
    std::optional<Range> range = {};
    std::optional<Binding> question = {};
    std::string selector = {};
    std::optional<Binding> computation = {};
    bool addressed = false;
};

Declaration namedFilter(const Source& at, const std::string& name,
                        const std::string& question, std::size_t column);
Request request(const std::string& expression, const Source& at = {"<input>"});

} // namespace strix
