// Complete only the token being edited. An incomplete command is never sent
// to the dispatcher, including when the cursor is inside a quoted argument.
#include "application/completion/options.hpp"
#include "application/help/help.hpp"
#include "inspection/annotations.hpp"
#include "standard/library.hpp"
#include "frontend/expressions/parse.hpp"

#include <algorithm>
#include <cctype>

namespace strix::completion {

bool Menu::accepts(const std::string& word) const {
    const auto same = [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); };
    return word.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), word.begin(), same);
}

void Menu::add(const std::string& word, std::string detail, bool more) {
    if (!accepts(word)) return;
    items.push_back({word, std::move(detail), more});
}

void Menu::instance(const World& world, const InstanceId& id, bool more) {
    const bool address = prefix.find('@') == 0;
    if (address && world.address(id.name).kind != Address::Kind::instance) return;

    const auto word = address ? "@" + id.name : id.name;
    if (!accepts(word)) return;

    const auto& object = world.instance(id);
    add(word, "^" + object.definition, more);
}

static void commands(Menu& menu, const Rulebook& rules) {
    for (const auto& [name, function] : rules.functions) {
        const auto* entry = rules.symbols.find(name);
        if (!entry || !entry->ready()) continue;
        menu.add(name, parameters(rules, name), !function.parameters.empty());
    }

    menu.add("^Strix", library::declarations().at("S").description);
    for (const auto& [name, entry] : library::declarations()) {
        if (name == "S" || library::find(name)) continue;
        menu.add(name, entry.description);
    }
    for (const auto& item : help::catalog()) {
        if (item.host == help::Host::shared) menu.add(item.name, item.arguments, !item.arguments.empty());
    }
    menu.add("?", "[selector or condition]", true);
    menu.add(";", "<id>", true);
    menu.add("@", "<address>");
}

static void definitions(Menu& menu, const Rulebook& rules, bool create) {
    for (const auto& [name, entry] : rules.symbols.all()) {
        const auto word = !create && menu.prefix.find('^') == 0 ? "^" + name : name;
        if (!entry.ready() || !menu.accepts(word)) continue;
        if (create) {
            if (!rules.catalog.instantiable(name)) continue;
            try {
                rules.catalog.realize({{"<create>"}, true, "_", name, {}});
            } catch (const std::runtime_error&) {
                continue;
            }
        } else if (!rules.catalog.instantiable(name) && (!rules.hasClause(name) || rules.peerGroup(name))) {
            continue;
        }
        menu.add(word);
    }
}

static void next(Menu& menu, World& world, const InputLog& log, const Words& words) {
    const auto& rules = world.rules();
    if (!words.empty() && words.front() == ":help") return helpTopics(menu, world, words);
    if (!words.empty() && words.front() == ":context") return context(menu, world, words);

    if (words.empty() || library::qualified(menu.prefix) || words.back() == ">>") {
        for (const auto& [key, operation] : library::operations()) {
            const auto word = menu.prefix.find('^') == 0 ? "^Strix" + key.substr(1) : key;
            menu.add(word, library::signature(operation), true);
        }
        if (!words.empty() && library::qualified(menu.prefix)) return;
    }
    if (words.empty()) {
        if (menu.prefix.find('@') == 0) return addresses(menu, world);
        operations(menu, world, words);
        commands(menu, rules);
        return;
    }

    const auto& verb = words.front();
    if (library::output(verb)) {
        if (menu.prefix.find('@') == 0) return addresses(menu, world);
        if (menu.prefix.find('^') == 0) return definitions(menu, rules, false);
        menu.hint = "<value>";
        return;
    }
    if (const auto* operation = library::find(verb)) {
        return parameter(menu, world, operation->signature, words.size() - 1);
    }

    const auto call = rules.functions.find(verb);
    if (call != rules.functions.end()) return parameter(menu, world, call->second, words.size() - 1);

    if (verb == ":preview") return operations(menu, world, Words(words.begin() + 1, words.end()), true);
    if (verb == ";" && words.size() == 2) return fields(menu, world, subjectId(world, words[1]), "");

    if (verb.front() != ':' && verb != ";" && verb != "?" && verb.front() != '@') {
        return operations(menu, world, words);
    }
    if (words.size() != 1) return;

    if (verb == "?" || verb == ":new") return definitions(menu, rules, verb == ":new");
    if (verb == ":load") menu.hint = "<file>";
    if (verb == ":log") {
        for (const auto& entry : log.entries()) menu.add(std::to_string(entry.number), entry.input);
    }

    const auto symbol = verb.substr(1);
    const bool check = verb.front() == '@' && (rules.hasClause(symbol) || rules.catalog.instantiable(symbol));
    if (verb == ";" || verb == ":relations" || check) {
        if (verb == ";" && menu.prefix.find('@') == 0) return;
        for (const auto& [id, item] : world.instances()) menu.instance(world, id);
    }
}

static bool annotations(Menu& menu, const World& world, const std::string& line) {
    const auto first = line.find_first_not_of(" \t");
    if (first == std::string::npos) return false;

    const auto start = line.find_last_of(" \t(") + 1;
    const auto word = line.substr(start);
    const bool tag = line[first] == '?' && word.find('%') == 0;
    const bool note = inspection::annotationAddress(word);
    if (!tag && !note) return false;

    menu.prefix = word;
    std::set<std::string> choices;
    const auto subject = note ? word.substr(1, word.rfind('.') - 1) : "";
    std::set<std::string> owners;
    if (note) {
        const auto paths = inspection::annotationOwners(world, subject);
        owners.insert(paths.begin(), paths.end());
    }

    for (const auto& [path, entry] : inspection::annotations(world)) {
        if (note && owners.count(path)) choices.insert("@" + subject + "." + entry.mark + entry.key);
        if (tag && entry.mark == '%') choices.insert("%" + entry.key);
    }
    for (const auto& choice : choices) menu.add(choice);
    return true;
}

// Group incomplete operands up to the cursor, including partially typed calls.
static Words partialWords(const std::string& text) {
    std::vector<std::size_t> positions;
    const auto parts = expression::tokens(text, {"<input>"}, &positions);
    std::vector<std::string> words;
    std::size_t first = 0;
    int depth = 0;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i] == "(") ++depth;
        if (parts[i] == ")" && depth) --depth;

        const auto end = positions[i] + parts[i].size();
        if (i + 1 < parts.size() && (depth || end == positions[i + 1])) continue;

        words.push_back(text.substr(positions[first], end - positions[first]));
        first = i + 1;
    }
    return words;
}

Menu suggest(World& world, const InputLog& log, const std::string& line) {
    Menu menu;
    try {
        if (annotations(menu, world, line)) return menu;
        auto words = partialWords(line);
        if (!words.empty() && line.back() != ' ' && line.back() != '\t') {
            menu.prefix = words.back();
            words.pop_back();
        }

        if (!words.empty() && words.front() == ":describe") words.erase(words.begin());
        next(menu, world, log, words);
    } catch (const std::runtime_error&) {
        // A partial address, string or operand may not resolve until the next keystroke.
    }
    return menu;
}

} // namespace strix::completion
