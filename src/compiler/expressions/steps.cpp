// An ordered change binds one request expression per row. Only the row
// decides whether refusal is optional or a reason to try the next choice.
#include "compiler/expressions/functions.hpp"
#include "frontend/expressions/parse.hpp"
#include "standard/library.hpp"

namespace strix::expression {

void orderedChange(Function& function, const Scope& scope, const Symbols& symbols, const Binding& clause) {
    for (auto row : clause.entries) {
        row.key = clause.key;
        const auto words = tokens(row.value, row.at);
        if (words.empty()) row.at.fail("expected an action in " + row.key);

        Step::Acceptance policy = Step::required;
        const auto modifier = library::canonical(words.front());
        if (modifier == "S.attempt") policy = Step::attempt;
        if (modifier == "S.first") policy = Step::first;

        if (policy != Step::required) {
            const auto prefix = row.value.find_first_not_of(" \t", words.front().size());
            if (prefix == std::string::npos) row.at.fail("expected an action after " + modifier);
            row.at.valueColumn += prefix;
            row.value.erase(0, prefix);
        }

        const auto result = parse(function, scope, symbols, row);
        function.steps.push_back({result, policy});
    }
}

} // namespace strix::expression
