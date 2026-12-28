// Encode control bytes without exposing terminal escapes or splitting a state record across lines.
#include "frontend/source/strings.hpp"

#include <cctype>

namespace strix {

std::string quoteText(const std::string& value) {
    static const char hex[] = "0123456789abcdef";
    std::string result = "\"";
    for (const unsigned char ch : value) {
        if (ch == '\n') result += "\\n";
        else if (ch == '\r') result += "\\r";
        else if (ch == '\t') result += "\\t";
        else if (ch < 32 || ch == 127) {
            result += "\\x";
            result += hex[ch >> 4];
            result += hex[ch & 15];
        } else {
            if (ch == '"' || ch == '\\') result += '\\';
            result += ch;
        }
    }
    return result + '"';
}

std::string readText(const std::string& literal, const Source& at) {
    if (literal.size() < 2 || (literal.front() != '"' && literal.front() != '\'') ||
        literal.back() != literal.front()) {
        at.fail("expected one quoted string");
    }

    std::string result;
    const auto end = literal.size() - 1;
    for (std::size_t i = 1; i < end; ++i) {
        if (literal[i] == literal.front()) at.fail("expected one quoted string");
        if (literal[i] != '\\') {
            result += literal[i];
            continue;
        }

        if (++i == end) at.fail("expected one quoted string");
        const auto ch = literal[i];
        if (ch == 'n') result += '\n';
        else if (ch == 'r') result += '\r';
        else if (ch == 't') result += '\t';
        else if (ch == 'x' && i + 2 < end &&
                 std::isxdigit(static_cast<unsigned char>(literal[i + 1])) &&
                 std::isxdigit(static_cast<unsigned char>(literal[i + 2]))) {
            result += static_cast<char>(std::stoi(literal.substr(i + 1, 2), nullptr, 16));
            i += 2;
        } else {
            result += ch;
        }
    }
    return result;
}

} // namespace strix
