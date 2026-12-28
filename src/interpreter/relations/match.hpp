// Match one or more sources against the same question. Preserve the
// complete rows until the caller requests an answer for the open positions.
#pragma once

#include "interpreter/relations/reader.hpp"

namespace strix::relations {

class Search {
public:
    Search(const Reader& links, const std::string& path, std::optional<Scalar> target, bool symmetric = false);

    const std::string& first() const { return path.front(); }
    void inspect(const Scalar& source);
    Facts rows;

private:
    const Reader& links;
    std::string name;
    Keys path;
    std::optional<Scalar> target;
    bool symmetric;

    void append(const Fact& row, const Keys& steps);
    void visit(const Scalar& source, const Keys& steps, const std::string& key);
};

Value answer(Facts rows, const std::string& path, bool hasSource, bool hasTarget);

} // namespace strix::relations
