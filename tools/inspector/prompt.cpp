// Only explicit submission leaves the editor. Recall reads saved commands
// into a draft, and completion replaces just the unfinished token.
#include "inspector/model.hpp"

#include <utility>

namespace strix::browser {

void Model::startInput(Mode next, std::string initial) {
    mode = next;
    input = std::move(initial);
    recalled = 0;
    draft.clear();
    if (mode != Mode::search) suggest();
}

std::string Model::inputLine() const {
    if (mode != Mode::arguments) return input;

    if (const auto& operation = current()->operation) {
        return ":preview " + operation->input + " " + input;
    }

    const auto& check = *current()->check;
    return ":preview " + check.rule + " " + check.subject.name + " " + input;
}

void Model::suggest() {
    choice = 0;
    hints = completion::suggest(world, *log, inputLine());
}

bool Model::recalls(int code) const {
    if (mode != Mode::command || log->entries().empty()) return false;
    if (code != up && code != down) return false;

    // Keep moving through history until the recalled line is edited or the draft returns.
    if (recalled || hints.items.size() < 2) return true;
    return input.empty() && choice == 0 && code == up;
}

void Model::recall(int code) {
    const auto& entries = log->entries();
    if (code == up) {
        if (recalled == entries.size()) return;
        if (!recalled) draft = input;
        ++recalled;
    } else {
        if (!recalled) return;
        --recalled;
    }

    input = recalled ? entries[recalled - 1].input : draft;
    suggest();
}

void Model::edit(int code) {
    const bool search = mode == Mode::search;
    if (code == 27) {
        if (search) cursor = beforeSearch;
        mode = Mode::list;
        refresh();
        return;
    }

    if (code == '\n' || code == '\r') {
        const bool arguments = mode == Mode::arguments;
        mode = Mode::list;
        if (search || input.empty()) return;
        if (arguments) return propose(input);

        auto report = log->submit(world, show, input);
        refreshAfterCommand();
        if (!report.text.empty()) read(std::move(report), Mode::result);
        return;
    }

    if (recalls(code)) return recall(code);

    if (!search && !hints.items.empty()) {
        const bool previous = code == up || code == left || code == backTab;
        if (previous || code == down || code == right) {
            const auto size = static_cast<int>(hints.items.size());
            choice = (choice + (previous ? size - 1 : 1)) % size;
            return;
        }
        if (code == '\t') {
            const auto& option = hints.items.at(choice);
            input.resize(input.size() - hints.prefix.size());
            input += option.word;
            if (option.more) input += ' ';
            recalled = 0;
            return suggest();
        }
    }

    if (code == 8 || code == 127) {
        if (!input.empty()) input.pop_back();
    } else if (code >= 32 && code < 256) {
        if (!search && input == ";" && code != ' ') input.push_back(' ');
        input.push_back(static_cast<char>(code));
    } else {
        return;
    }

    if (!search) {
        recalled = 0;
        return suggest();
    }

    cursor.query = input;
    cursor.index = 0;
    refresh();
}

} // namespace strix::browser
