// Retain output operands for the ordinary capture pass. Quoted data cannot introduce a statement.
#include "frontend/source/output.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

namespace strix {

std::optional<Binding> outputStatement(const std::string& text, const Source& at) {
    const auto verb = text.substr(0, text.find_first_of(" \t"));
    if (library::output(verb)) {
        const auto first = text.find_first_not_of(" \t", verb.size());
        if (first == std::string::npos || text[first] == ':') at.fail("expected a value after " + verb);

        return Binding{at, library::canonical(verb), text.substr(first), {}};
    }

    if (text.find(">>") == std::string::npos) return {};
    const auto words = expression::tokens(text, at);
    for (std::size_t i = 1; i + 1 < words.size(); ++i) {
        if (words[i] != ">>" || !library::output(words[i + 1])) continue;
        return Binding{at, library::canonical(words[i + 1]), text, {}};
    }
    return {};
}

} // namespace strix
