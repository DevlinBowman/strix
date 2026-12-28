// Route submitted source through the compiler or a live World and return typed results to hosts.
#pragma once

#include "runtime/subjects/invoke.hpp"

namespace strix::session {

struct Answer {
    std::string path;
    Value value;
    bool expand = false;
    CallTrace trace = {};
};

struct ReferenceView {
    std::string name;
    std::optional<InstanceId> subject = {};
};

struct InstanceView {
    InstanceId subject;
    std::string field;
};

struct Output {
    Value value;
    bool newline;
};

using Outputs = std::vector<Output>;
using Paths = std::vector<std::string>;
using Effects = std::vector<Invocation>;
using Result = std::variant<std::string, Answer, ReferenceView, InstanceView, Paths, Outputs, Effects>;

struct Loaded {
    Outputs outputs;
    bool extended;
};

Loaded load(World& world, Document source);
Outputs output(const World& world, const std::vector<Binding>& statements);
Result submit(World& world, const std::string& text, Execution mode = Execution::apply,
              const Providers& providers = {}, const RouteObserver& routed = {});

} // namespace strix::session
