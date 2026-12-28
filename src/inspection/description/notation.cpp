// Index the symbol reference from the same notes that supply the English templates.
#include "inspection/description/reading.hpp"
#include "frontend/source/strings.hpp"

#include <sstream>

namespace strix::inspection::reading {
namespace {

std::string metadata(const Declaration& item, const std::string& key) {
    const auto* value = note(item.annotations, key);
    return value ? readText(value->value, value->at) : std::string{};
}

struct Notation {
    std::map<std::string, std::string> contexts;
    std::map<std::string, std::string> projections;

    Notation() {
        for (const auto& item : readingDefinitions()) {
            const auto meaning = metadata(item, "Meaning");
            const auto example = metadata(item, "Example");
            std::istringstream marks(metadata(item, "Mark") + " " + metadata(item, "Marks"));
            std::string mark;
            while (marks >> mark) {
                if (meaning.empty()) item.at.fail("missing meaning for " + mark);

                auto& entry = contexts[mark];
                if (example.empty()) entry = "    " + meaning + "\n" + entry;
                else entry += "    " + example + "\n        " + meaning + "\n";
                if (item.parent == "Question" && mark.size() > 1 && mark.front() == '?') {
                    projections.emplace(mark.substr(1), item.name);
                    contexts["?"] += "    " + mark + "\n        " + meaning + "\n";
                }
            }
        }
    }
};

const Notation& notation() {
    static const Notation index;
    return index;
}

} // namespace

std::string contexts(const std::string& mark) {
    const auto& index = notation().contexts;
    const auto found = index.find(mark);
    if (found == index.end()) return {};
    return mark + "\n" + found->second;
}

std::string project(const Request& query, const std::string& source) {
    if (query.projection.empty()) return source;
    const auto& index = notation().projections;
    const auto found = index.find(query.projection);
    if (found == index.end()) throw std::runtime_error("unknown request ?" + query.projection);

    Words args{source};
    if (!query.argument.empty()) args.push_back(query.argument);
    return say(found->second, args);
}

} // namespace strix::inspection::reading

namespace strix::inspection {

const std::map<std::string, std::string>& symbolReadings() {
    return reading::notation().contexts;
}

} // namespace strix::inspection
