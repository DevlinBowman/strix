// Compile the classifier with only the language evaluator. It cannot see
// a World's state or be shadowed by the Universe it is helping to link.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "compiler/universe/policies.hpp"
#include "language/universe/source.hpp"

#include <sstream>

namespace strix::strata {
namespace {

constexpr char classifier[] = "Strata.PolicyRole";

Module definitions() {
    std::istringstream input(source::policies);
    return collect(read(input, source::policyPath), {}, ExternalBindings::data, Layer::strix);
}

struct PolicyReader {
    Module code = definitions();
    Catalog catalog = Catalog::link(code);

    PolicyReader() {
        linkFunctions(code.functions, catalog, code.symbols);
        code.symbols.require(classifier);
    }
};

} // namespace

Atom policyRole(const Evaluation& universe, bool writes, const std::string& function) {
    static const PolicyReader reader;
    Evaluation view{reader.code.functions, reader.catalog, reader.code.symbols};
    view.provider = [&universe] { return universe; };

    const Reference policy{function, false, Layer::universe};
    const auto result = view.callValue(classifier, {writes, policy});
    return std::get<Atom>(std::get<Scalar>(result));
}

} // namespace strix::strata
