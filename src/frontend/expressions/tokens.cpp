// Recognize whole references, strings and operators before assigning meaning
// to names. Dots stay attached for qualified symbols and local field access.
#include "frontend/expressions/parse.hpp"

#include <cctype>

namespace strix::expression {

static std::size_t quotedEnd(const std::string& text, std::size_t start, const Source& at) {
    for (auto i = start + 1; i < text.size(); ++i) {
        if (text[i] == '"') return i + 1;
        if (text[i] == '\\') ++i;
    }
    at.fail("unclosed string");
}

static bool position(const std::string& text, std::size_t dot) {
    if (text[dot] != '.' || dot + 1 == text.size()) return false;
    if (text[dot + 1] == '(') return true;

    const auto digit = dot + (text[dot + 1] == '-' ? 2 : 1);
    return digit < text.size() && std::isdigit(static_cast<unsigned char>(text[digit]));
}

std::vector<std::string> tokens(const std::string& text, const Source& at,
                                std::vector<std::size_t>* offsets) {
    std::vector<std::string> result;
    const std::string delimiters = " \t()[]\"+-*/%<>=!#|";
    std::size_t start = 0;
    while ((start = text.find_first_not_of(" \t", start)) != std::string::npos) {
        auto end = start + 1;
        const auto c = text[start];
        if (text.compare(start, 2, "..") == 0) {
            ++end;
        } else if (c == '"') {
            end = quotedEnd(text, start, at);
        } else if (delimiters.find(c) == std::string::npos && !position(text, start)) {
            end = text.find_first_of(delimiters, start);
            if (end == std::string::npos) end = text.size();
            // Keep named paths intact. Split at a range, a positional step or a field following an index.
            for (auto dot = start + 1; dot < end; ++dot) {
                if (text[dot] != '.') continue;
                if (!position(text, dot) && text.compare(dot, 2, "..") != 0 &&
                    !std::isdigit(static_cast<unsigned char>(c))) continue;

                end = dot;
                break;
            }
        } else if ((c == '>' || c == '=') && end < text.size() && text[end] == '>') {
            ++end;
        } else if (c == '<' || c == '>' || c == '=' || c == '!') {
            if (end < text.size() && text[end] == '=') ++end;
        }

        if (offsets) offsets->push_back(start);
        result.push_back(text.substr(start, end - start));
        start = end;
    }
    return result;
}

} // namespace strix::expression
