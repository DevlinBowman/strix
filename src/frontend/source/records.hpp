// Keep a named data block in its enclosing declaration until indentation
// returns to the next sibling. The resulting definitions use ordinary names.
#pragma once

#include "frontend/source/members.hpp"

namespace strix {

class Records {
public:
    explicit Records(Document& source) : source(source) {}

    void begin(std::size_t column);
    Declaration& owner() { return source[current]; }
    bool child(Members& members, const Source& at, const std::string& text, std::size_t column);
    void bind(Members& members, const Source& at, const std::string& text, std::size_t column);

private:
    struct Scope {
        std::size_t owner;
        std::size_t indent;
        Members members;
    };

    Document& source;
    std::size_t current = 0;
    std::size_t header = 0;
    std::vector<Scope> enclosing;

    void enter(Members& members, std::size_t indent, Declaration record);
};

} // namespace strix
