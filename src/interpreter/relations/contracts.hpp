// Read linked requirements before a World exists. Discovery and later
// questions consume the same ordered rows, including the function result.
#pragma once

#include "language/catalog.hpp"

namespace strix::relations {

struct Contract {
    Reference source;
    Layer layer;
    Facts rows = {};

    void add(const std::string& key, const std::string& type);
    void schema(const Definition& definition);
    void parameters(const expression::Function& function, std::size_t start = 0);

private:
    Scalar typeOf(const std::string& name) const;
};

} // namespace strix::relations
