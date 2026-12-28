// Keep the first help menu short, then offer matching symbols and project
// names without evaluating the expression being typed.
#include "application/completion/options.hpp"
#include "application/help/help.hpp"
#include "inspection/catalog.hpp"
#include "inspection/description/description.hpp"
#include "inspection/manual/chapters.hpp"
#include "standard/library.hpp"

#include <set>

namespace strix::completion {

void helpTopics(Menu& menu, const World& world, const Words& words) {
    const bool manual = words.size() == 2 && words[1] == "manual";
    if (manual) {
        for (const auto& chapter : inspection::manual::chapters()) {
            menu.add(chapter.number, chapter.title);
            if (!menu.prefix.empty()) menu.add(chapter.title, chapter.book);
        }
        return;
    }
    if (words.size() != 1) return;

    std::set<std::string> seen;
    const auto offer = [&](const std::string& name, const std::string& detail = {}) {
        if (menu.accepts(name) && seen.insert(name).second) menu.add(name, detail, name == "search");
    };
    for (const auto& section : help::sections()) offer(section);
    for (const auto& item : help::catalog()) {
        offer(item.name, item.summary);
        if (!menu.prefix.empty() && item.name.front() == ':') offer(item.name.substr(1), item.summary);
    }
    if (menu.prefix.empty()) return;

    for (const auto& [name, entry] : library::declarations()) offer(name, entry.description);
    for (const auto& [mark, text] : inspection::symbolReadings()) offer(mark);
    const auto qualifier = menu.prefix.find_first_of("@^") == 0 ? menu.prefix.substr(0, 1) : "";
    for (const auto& [name, entry] : world.rules().symbols.all()) {
        if (entry.defined() && name.front() != ';') offer(qualifier + name);
    }
    if (qualifier == "^") return;

    for (const auto& [id, item] : world.instances()) offer(qualifier + id.name);
    for (const auto& op : inspection::assignedOperations(world)) offer(qualifier + op.address(), op.name);
}

} // namespace strix::completion
