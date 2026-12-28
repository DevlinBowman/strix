// Route a help topic to its owning reference. Never submit the topic as a
// session command, even when the example names an action or a file.
#include "application/help/help.hpp"
#include "inspection/description/description.hpp"
#include "inspection/manual/chapters.hpp"
#include "standard/library.hpp"

#include <algorithm>
#include <cctype>

namespace strix::help {

const std::vector<std::string>& sections() {
    static const std::vector<std::string> names = {
        "commands", "manual", "search", "syntax", "symbols", "library",
        "world", "actions", "functions", "filters", "definitions"
    };
    return names;
}

namespace {

namespace manual = inspection::manual;

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::string commandPage(const Command& item) {
    auto result = item.name;
    if (!item.arguments.empty()) result += " " + item.arguments;
    return result + "\n\n" + item.summary + "\n" + item.detail + "\n\nExample\n    " + item.example + "\n";
}

std::string symbols() {
    std::string result = "Symbols and keywords    Try :help @ or :help ?count\n";
    std::size_t width = 0;
    for (const auto& [mark, reading] : inspection::symbolReadings()) {
        if (width + mark.size() > 70) {
            result += '\n';
            width = 0;
        }
        result += "  " + mark;
        width += mark.size() + 2;
    }
    return result + "\n";
}

std::string home(bool loaded) {
    std::string result =
        "Strix help\n"
        "  :help commands       Show command syntax. Try :help :preview for examples.\n"
        "  :help manual         Browse the built-in guides by title or number.\n"
        "  :help search <text>  Find a section. Try :help search binding.\n"
        "  :help syntax         Browse declarations, expressions and questions.\n"
        "  :help symbols        Look up notation. Try :help @ or :help ?count.\n"
        "  :help library        Browse native calls. Try :help S.string.split.\n";
    if (loaded) result += "  :help world          Browse actions, functions, filters and definitions.\n";
    return result + "\n" + listing(false);
}

} // namespace

std::string lookup(const std::string& input, const World* world) {
    const auto topic = trim(input);
    if (topic.empty()) return home(world != nullptr);

    auto key = topic;
    for (auto& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (key == "commands") return listing(true) + "\nUse :help <command> for details and an example.\n";
    if (key == "symbols") return symbols();
    if (key == "syntax") return manual::contents("Syntax");
    if (key == "library") return library::describe("S") + "\n" + manual::contents("Library");
    if (key == "manual" || key == "topics") return manual::contents();

    const auto first = key.find_first_of(" \t");
    const auto verb = key.substr(0, first);
    if (verb == "search" || verb == "manual") {
        const auto term = trim(topic.substr(verb.size()));
        if (term.empty()) return "Use :help search <text>. Try :help search binding.\n";
        return manual::lookup(term, verb == "search");
    }

    for (const auto& item : catalog()) {
        if (item.name == key || item.name == ":" + key) return commandPage(item);
    }
    const auto native = library::describe(topic);
    if (!native.empty()) return native + manual::operation(library::canonical(topic));

    const auto& readings = inspection::symbolReadings();
    const auto reading = readings.find(topic);
    if (reading != readings.end()) return topic + "\n" + reading->second;

    const auto& names = sections();
    if (std::find(names.begin(), names.end(), key) != names.end()) {
        if (world) return worldTopic(*world, key);
        return "Open a project with strix <project>, then enter :help " + key +
               ". For the manual, use strix --help search " + key + ".\n";
    }
    if (world) {
        const auto detail = worldTopic(*world, topic);
        if (!detail.empty()) return detail;
    }
    return manual::lookup(topic);
}

} // namespace strix::help
