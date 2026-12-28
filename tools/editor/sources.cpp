// Read a consistent snapshot of disk files and unsaved buffers. Keep the wire
// format independent of path punctuation and report byte positions to Neovim.
#include "index.hpp"
#include "editor/definitions.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace strix::editor {
namespace fs = std::filesystem;

static std::map<std::string, std::string> definitionsByName;

// An editor can pass a full path or just the command name as argv[0].
// Resolve the same executable in both cases before following development links.
static fs::path executablePath(const fs::path& command) {
    if (command.has_parent_path()) return command;

    const auto* path = std::getenv("PATH");
    if (!path) return command;

#ifdef _WIN32
    constexpr char separator = ';';
#else
    constexpr char separator = ':';
#endif
    std::istringstream search(path);
    std::string directory;
    while (std::getline(search, directory, separator)) {
        auto candidate = fs::path(directory) / command;
        std::error_code error;
#ifdef _WIN32
        if (!candidate.has_extension()) candidate += ".exe";
#else
        if (::access(candidate.c_str(), X_OK) != 0) continue;
#endif
        if (fs::is_regular_file(candidate, error)) return candidate;
    }

    return command;
}

void locateDefinitions(const fs::path& executable) {
    const auto bin = fs::weakly_canonical(fs::absolute(executablePath(executable))).parent_path();
    auto directory = (bin / definitions::installed).lexically_normal();
    std::ifstream development(bin / "strix-editor.source");
    std::string root;
    if (std::getline(development, root) && !root.empty()) directory = root;

    for (const auto* file : definitions::files) {
        const auto path = directory / file;
        if (fs::is_regular_file(path)) definitionsByName.emplace(file, path.string());
    }
}

static void position(const Span& span) {
    const auto definition = definitionsByName.find(span.at.file);
    const auto& path = definition == definitionsByName.end() ? span.at.file : definition->second;
    std::cout << path << '\0' << span.at.line << '\0'
              << span.start << '\0' << span.length << '\0';
}

void describeSymbol(const Span& site, const std::string& kind, const std::string& name,
                    const std::string& owner, const std::string& type) {
    std::cout << "symbol" << '\0';
    position(site);
    std::cout << kind << '\0' << name << '\0' << owner << '\0' << type << '\0';
}

void diagnostic(const Span& site, const std::string& message) {
    std::cout << "error" << '\0';
    position(site);
    std::cout << message << '\0';
}

void callSite(const Span& site) {
    std::cout << "call" << '\0';
    position(site);
}

void link(const Span& use, const Span& target) {
    std::cout << "link" << '\0';
    position(use);
    position(target);
}

void Sources::readEdits() {
    std::string file, text;
    while (std::getline(std::cin, file, '\0') && !file.empty()) {
        if (!std::getline(std::cin, text, '\0')) break;
        edits.emplace(fs::weakly_canonical(fs::absolute(file)).string(), text);
    }
}

ProjectInput Sources::input() {
    ProjectInput input;
    input.read = [this](const fs::path& file) { return load({file.string()}); };
    for (const auto& [path, text] : edits) {
        if (!fs::exists(path)) input.additions.insert(path);
    }
    return input;
}

Document Sources::load(const std::vector<std::string>& paths) {
    Document result;
    for (const auto& path : paths) {
        if (reportFiles) std::cout << "file" << '\0' << path << '\0';
        auto& rows = lines[path];
        const auto edited = edits.find(path);
        std::string text;
        if (edited != edits.end()) {
            text = edited->second;
        } else {
            std::ifstream file(path);
            if (!file) Source{path}.fail("cannot read file");

            text.assign(std::istreambuf_iterator<char>(file), {});
        }

        std::istringstream input(text);
        std::string row;
        while (std::getline(input, row)) rows.push_back(row);

        input.clear();
        input.seekg(0);
        auto items = read(input, path);
        result.insert(result.end(), std::make_move_iterator(items.begin()), std::make_move_iterator(items.end()));
    }
    return result;
}

const std::string& Sources::line(const Source& at) const {
    return lines.at(at.file).at(at.line - 1);
}

Span Sources::key(const Source& at, const std::string& name) const {
    return {at, line(at).find(name), name.size()};
}

void Sources::error(const std::exception& error, Source fallback) const {
    if (const auto* failure = dynamic_cast<const Failure*>(&error)) {
        const auto& finding = failure->diagnostic;
        const auto& at = finding.origin.at;
        diagnostic({at.line ? at : fallback}, finding.detail.empty() ? finding.explanation : finding.detail);
        return;
    }
    diagnostic({fallback}, error.what());
}

} // namespace strix::editor
