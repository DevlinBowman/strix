// Resolve requests for authored detail and inspection-only annotations without adding World fields.
#include "application/session/requests.hpp"
#include "inspection/annotations.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

#include <sstream>

namespace strix::session {

static std::optional<Result> tagQuestion(const World& world, std::string body, const Source& at) {
    const auto words = expression::tokens(body, at);
    if (!inspection::tagExpression(words)) return {};

    const bool count = words.back() == "?count";
    if (count) body.resize(body.rfind("?count"));
    auto paths = inspection::tagged(world, body);
    if (!count) return paths;
    return Answer{body, Scalar{static_cast<Number>(paths.size())}};
}

std::optional<Result> inspectInput(const World& world, const Binding& entry) {
    std::istringstream input(entry.value);
    std::string verb, name, field, extra;
    input >> verb;
    if (verb == "?") {
        std::getline(input >> std::ws, name);
        return tagQuestion(world, name, entry.at);
    }

    input >> name >> field;
    if (verb == ";") {
        if (name.empty() || (!field.empty() && !symbol(field)) || input >> extra) {
            throw std::runtime_error("expected ; id [field]");
        }
        return InstanceView{subjectId(world, name), field};
    }

    if (name.empty()) {
        if (inspection::annotationAddress(verb)) return Answer{verb, inspection::annotation(world, verb)};
        if (!library::find(verb)) {
            const auto description = library::describe(verb);
            if (!description.empty()) return description;
        }
    }

    if (verb.front() != '@' || !addressPath(verb.substr(1))) return {};
    const auto path = verb.substr(1);
    if (name.empty()) return ReferenceView{path};
    if (field.empty() && (addressPath(name) || (name.front() == '@' && addressPath(name.substr(1))))) {
        return ReferenceView{path, subjectId(world, name)};
    }
    return {};
}

} // namespace strix::session
