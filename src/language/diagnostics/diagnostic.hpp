// A finding retains its evidence and scoped addresses independently of presentation and live state.
#pragma once

#include "frontend/read.hpp"
#include "language/scalar.hpp"

#include <optional>
#include <stdexcept>

namespace strix {

enum class Evidence { pending, satisfied, missing, incompatible };

struct Expectation {
    std::string owner;
    std::string site;
    std::string field;
    std::string type;
    Source at;
    Evidence evidence;
    std::string reference = {};
};

struct Site {
    Layer layer = Layer::world;
    std::string path;
    Source at = {};
};

struct ObservationValue {
    std::string path;
    Scalar value;
    std::optional<Scalar> proposed = {};
};

struct Diagnostic {
    std::string type;
    std::string classification;
    Phase phase;
    Layer layer;
    Site origin;
    Site message;
    std::string explanation;
    std::string detail;
    std::string operation;
    std::string subject;
    std::string change;
    std::vector<ObservationValue> facts;
    std::vector<Site> dependencies;
    std::vector<Expectation> required;

    Diagnostic(std::string type, Phase phase, Site origin, std::string detail = {});
    bool useMessage(const Annotations& notes, Layer scope, const std::string& owner);
};

struct Failure : std::runtime_error {
    Diagnostic diagnostic;

    explicit Failure(Diagnostic finding, const std::string& summary = {});
};

Failure runtimeFailure(const std::string& type, const std::string& detail, const std::string& origin = {});
const Document& diagnosticDefinitions();
std::string describe(const Diagnostic& finding);
std::string report(const std::exception& error);

} // namespace strix
