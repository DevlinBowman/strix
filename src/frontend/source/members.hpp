// Track the indentation of the last binding only for child notes and ordered rows.
#pragma once

#include "frontend/read.hpp"

namespace strix {

// Use the same peer separator for inline clauses and indented expression rows.
void mutationRows(Binding& clause);

struct Members {
    std::size_t indent = 0;
    bool block = false;

    bool child(Declaration& item, const Source& at, const std::string& line, std::size_t column);
    void append(Declaration& item, Binding field, std::size_t column);
};

} // namespace strix
