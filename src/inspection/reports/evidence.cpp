// Keep the original report's line emphasis when combining a command with its
// resolved inputs, calculations and checks from the same execution.
#include "inspection/reports/evidence.hpp"
#include "inspection/reports/inspect.hpp"

#include <algorithm>
#include <sstream>

namespace strix {

std::string InputRecord::heading() const {
    return std::to_string(number) + "  " + input;
}

void InputRecord::append(const Report& part) {
    if (evidence.text.empty()) evidence.text = "> " + input + "\n";
    if (part.text.empty()) return;

    evidence.text += '\n';
    const auto offset = std::count(evidence.text.begin(), evidence.text.end(), '\n');
    for (const auto& [line, mark] : part.lines) evidence.lines.emplace(offset + line, mark);
    evidence.text += part.text;
}

void InputRecord::applied(const Change& change) {
    std::ostringstream out;
    inspect(out, change);
    append({out.str()});
    append(trace(change.admission));
}

void InputRecord::previewed(const Preview& proposal) {
    std::ostringstream out;
    preview(out, proposal, true);
    append({out.str()});
    append(trace(proposal.change.admission));
}

void InputRecord::observed(const expression::Function& function, const std::vector<Scalar>& arguments,
                           const Observation& result) {
    std::ostringstream out;
    showArguments(out, function, arguments, 0);
    for (const auto& read : result.reads) observation(out, {}, read);
    printResult(out, result.value);
    append({out.str()});

    for (const auto& check : result.decisions) append(trace(check));
}

} // namespace strix
