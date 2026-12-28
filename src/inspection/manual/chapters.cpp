// Index the published guides once. Preserve literal program lines and turn
// Markdown links and tables into readable text for any prompt host.
#include "inspection/manual/chapters.hpp"
#include "inspection/manual/guides.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace strix::inspection::manual {
namespace {

std::string lower(std::string text) {
    for (auto& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

std::string plain(const std::string& line) {
    std::string result;
    bool literal = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '`') {
            literal = !literal;
        } else if (!literal && line.compare(i, 2, "**") == 0) {
            ++i;
        } else if (line.compare(i, 2, "\\|") == 0) {
            result += line[++i];
        } else if (!literal && line[i] == '[') {
            const auto end = line.find(']', i + 1);
            if (end != std::string::npos && line.compare(end, 2, "](") == 0) {
                const auto close = line.find(')', end + 2);
                if (close != std::string::npos) {
                    result += plain(line.substr(i + 1, end - i - 1));
                    i = close;
                    continue;
                }
            }
            result += line[i];
        } else {
            result += line[i];
        }
    }
    if (result.size() >= 4 && result.front() == '|' && result.back() == '|') {
        return "    " + result.substr(2, result.size() - 4);
    }
    return result;
}

void index(std::vector<Chapter>& entries, const std::string& book, const char* document) {
    std::istringstream source(document);
    bool code = false;
    std::string line;
    while (std::getline(source, line)) {
        if (line.find("```") == 0) {
            code = !code;
            continue;
        }
        if (!code && line.find("# ") == 0) {
            entries.push_back({{}, book, plain(line.substr(2)), {}});
            continue;
        }
        const auto level = line.find_first_not_of('#');
        if (!code && (level == 2 || level == 3) && line[level] == ' ') {
            entries.push_back({{}, book, plain(line.substr(level + 1)), {}});
            continue;
        }
        if (entries.empty() || (!code && line.find("| ---") == 0)) continue;

        auto& text = entries.back().text;
        if (line.empty() && text.empty()) continue;
        text += code && !line.empty() ? "    " + line : plain(line);
        text += '\n';
    }
}

std::string entry(const Chapter& chapter) {
    return "    " + chapter.number + "  " + chapter.title + "\n";
}

} // namespace

const std::vector<Chapter>& chapters() {
    static const auto books = [] {
        std::vector<Chapter> result;
        index(result, "Manual", guide);
        index(result, "Syntax", syntax);
        index(result, "Library", library);
        for (std::size_t i = 0; i < result.size(); ++i) result[i].number = std::to_string(i + 1);
        return result;
    }();
    return books;
}

std::string contents(const std::string& book) {
    std::string result = "Open a section with :help <number> or :help <title>.\n";
    std::string group;
    for (const auto& chapter : chapters()) {
        if (!book.empty() && book != chapter.book) continue;
        if (group != chapter.book) {
            group = chapter.book;
            result += "\n" + group + "\n";
        }
        result += entry(chapter);
    }
    return result;
}

std::string lookup(const std::string& topic, bool search) {
    if (topic.empty()) return contents();

    const auto term = lower(topic);
    std::string matches;
    for (const auto& chapter : chapters()) {
        const auto title = lower(chapter.title);
        if (!search && (topic == chapter.number || title == term)) {
            return chapter.title + "\n\n" + chapter.text;
        }
        if (title.find(term) != std::string::npos || lower(chapter.text).find(term) != std::string::npos) {
            matches += entry(chapter);
        }
    }
    if (matches.empty()) return "No manual entry for " + topic + ". Try :help or :help manual.\n";
    return "Manual matches for " + topic + "    Open with :help <number>\n" + matches;
}

std::string operation(const std::string& name) {
    for (const auto& chapter : chapters()) {
        if (chapter.book != "Library") continue;

        std::istringstream rows(chapter.text);
        std::string line;
        while (std::getline(rows, line)) {
            const auto split = line.find(" | ");
            if (split == std::string::npos) continue;
            if (line.substr(0, split).find(name + " ") == std::string::npos) continue;

            return line.substr(split + 3) + "\n";
        }
    }
    return {};
}

} // namespace strix::inspection::manual
