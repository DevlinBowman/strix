// Use the original compiler to build the seed and supply an independent
// reference for graph comparison. Executing a Strix graph skips this path.
#include "program.hpp"

#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"

namespace bootstrap {

Program native(const std::vector<std::string>& files) {
    auto code = strix::collect(strix::readFiles(files));
    auto catalog = strix::Catalog::link(code);
    strix::linkFunctions(code.functions, catalog, code.symbols);
    for (const auto& entry : code.functions) code.symbols.require(entry.first);

    return Program(std::move(code), std::move(catalog));
}

} // namespace bootstrap
