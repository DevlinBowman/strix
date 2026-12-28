// Resolve explanations from the native Strix document without publishing its names into a World.
#include "language/diagnostics/diagnostic.hpp"
#include "language/native.hpp"
#include "frontend/source/strings.hpp"

#include <algorithm>
#include <sstream>

namespace strix {

const Document& diagnosticDefinitions() {
    static const auto definitions = [] {
        std::istringstream source(native::diagnostics);
        return read(source, native::diagnosticPath);
    }();
    return definitions;
}

bool Diagnostic::useMessage(const Annotations& notes, Layer scope, const std::string& owner) {
    for (const auto& note : notes) {
        if (note.mark != '-' || note.key != "Message") continue;
        if (note.value.empty() || note.value.front() != '"') continue;

        try {
            explanation = readText(note.value, note.at);
        } catch (const Failure&) {
            // An unusable note cannot change the underlying decision.
            continue;
        }
        message = {scope, owner + ".-Message", note.at};
        return true;
    }
    return false;
}

Diagnostic::Diagnostic(std::string code, Phase detected, Site site, std::string reason)
    : type(std::move(code)), phase(detected), layer(Layer::strix),
      origin(std::move(site)), detail(std::move(reason)) {
    const auto& definitions = diagnosticDefinitions();
    auto name = type;
    while (!name.empty()) {
        const auto found = std::find_if(definitions.begin(), definitions.end(), [&](const Declaration& item) {
            return item.name == name;
        });
        if (found == definitions.end()) throw std::logic_error("unknown Strix diagnostic " + name);

        if (message.path.empty()) useMessage(found->annotations, Layer::strix, "Strix." + name);
        classification = name;
        name = found->parent;
    }

    if (classification != "Invalid") layer = origin.layer;
}

Failure::Failure(Diagnostic finding, const std::string& summary)
    : std::runtime_error(summary.empty() ? finding.detail : summary), diagnostic(std::move(finding)) {}

Failure runtimeFailure(const std::string& type, const std::string& detail, const std::string& origin) {
    return Failure({type, Phase::runtime, {Layer::world, origin}, detail});
}

void Source::fail(const std::string& message, const std::string& type, Phase phase) const {
    throw Failure({type, phase, {Layer::world, {}, *this}, message}, location() + ": " + message);
}

} // namespace strix
