// Present frozen observations directly. Formatting never reads live state or resolves names again.
#include "language/diagnostics/diagnostic.hpp"
#include "language/applications/value.hpp"
#include "frontend/source/strings.hpp"

#include <iomanip>
#include <sstream>

namespace strix {
namespace {

std::string value(const Scalar& item) {
    if (const auto* flag = std::get_if<bool>(&item)) return *flag ? "true" : "false";
    if (const auto* number = std::get_if<Number>(&item)) return std::to_string(*number);
    if (const auto* text = std::get_if<std::string>(&item)) return quoteText(*text);
    if (const auto* atom = std::get_if<Atom>(&item)) return atom->text;
    if (const auto* id = std::get_if<InstanceId>(&item)) return "@" + id->name;
    if (const auto* held = std::get_if<Application>(&item)) return spelling(*held);
    if (const auto* event = std::get_if<RecordedAction>(&item)) return spelling(*event);
    if (const auto* group = std::get_if<Nested>(&item)) {
        std::string text = "+(";
        for (const auto& entry : group->data->items) {
            if (text.size() > 2) text += " | ";
            text += value(entry);
        }
        return text + ")";
    }
    return "@" + std::get<Reference>(item).name;
}

std::string scope(Layer layer) {
    if (layer == Layer::world) return "World";
    if (layer == Layer::universe) return "Universe";
    return "Strix";
}

std::string address(const Site& site) {
    if (site.path.empty()) return {};
    if (site.layer == Layer::strix) return "@" + site.path;
    return "@" + site.path + "  [" + scope(site.layer) + "]";
}

} // namespace

std::string describe(const Diagnostic& finding) {
    std::ostringstream out;
    const auto row = [&](const std::string& key, const std::string& text) {
        if (!text.empty()) out << "    " << std::left << std::setw(13) << key << " " << text << '\n';
    };

    out << finding.classification << '\n';
    row("Type", "@Strix." + finding.type);
    row("Layer", scope(finding.layer));
    row("Origin", address(finding.origin));
    row("Message", address(finding.message));
    const auto phase = finding.phase == Phase::reader ? "Reader" :
                       finding.phase == Phase::discovery ? "Discovery" : "Runtime";
    row("Detected by", std::string("Strix.") + phase);
    row("Source", finding.origin.at.location());
    row("Operation", finding.operation);
    if (!finding.subject.empty()) row("Subject", "@" + finding.subject);
    if (!finding.change.empty()) row("Change", "@" + finding.change);
    for (const auto& use : finding.dependencies) row("Referenced by", address(use));
    for (const auto& need : finding.required) {
        auto text = need.reference.empty() ? need.field : need.reference;
        if (!need.type.empty()) text += " : ^" + need.type;
        if (symbol(need.owner)) {
            text += "    @" + need.owner;
            if (symbol(need.site)) text += "." + need.site;
        }
        row("Required", text);
    }

    if (!finding.facts.empty()) out << '\n';
    for (const auto& fact : finding.facts) {
        auto text = value(fact.value);
        if (fact.proposed) text += " -> " + value(*fact.proposed);
        row(fact.path, text);
    }

    out << '\n';
    const bool nativeReason = finding.type == "DivisionByZero" || finding.type == "IntegerOverflow";
    if (!nativeReason && !finding.detail.empty() && finding.detail != finding.explanation) {
        out << "    " << finding.detail << '\n';
    }
    out << "    " << finding.explanation;
    return out.str();
}

std::string report(const std::exception& error) {
    if (const auto* failure = dynamic_cast<const Failure*>(&error)) return describe(failure->diagnostic);
    return error.what();
}

} // namespace strix
