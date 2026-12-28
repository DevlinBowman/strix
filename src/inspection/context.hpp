// Gather the declarations and evidence behind a single address. The terminal
// can preserve a report without retaining the World or rerunning the request.
#pragma once

#include "inspection/catalog.hpp"

namespace strix::inspection {

struct FieldUse {
    std::string model;
    Expectation requirement;
};

struct Context {
    Location target;
    Resolution evidence = {};
    std::string model = {};
    std::string valueType = {};
    std::vector<std::string> lineage = {};
    Document sources = {};
    std::optional<Declaration> opening = {};
    std::optional<Value> original = {};
    Facts incoming = {};
    std::optional<Diagnostic> connectionIssue = {};
    std::vector<FieldUse> consumers = {};
    std::vector<FieldUse> requirements = {};
    std::vector<std::string> derived = {};
    bool provided = false;
    bool pending = false;
    bool supplied = false;
};

Context context(const World& world, const std::string& path);

} // namespace strix::inspection
