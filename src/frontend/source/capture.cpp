// Resolve named sources to typed literals. Provider output is data and never parsed as new source lines.
#include "frontend/source/capture.hpp"
#include "frontend/source/strings.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace strix {
namespace {

ExternalValue textFile(const std::string& key, const Source& at) {
    namespace fs = std::filesystem;
    if (at.file.empty() || at.file.front() == '<') at.fail("$text requires a source file");
    const fs::path relative(key);
    if (relative.is_absolute()) at.fail("expected a relative $text path");

    const auto root = fs::canonical(fs::absolute(at.file).parent_path());
    const auto file = fs::canonical(root / relative);
    const auto path = file.lexically_relative(root);
    if (path.empty() || *path.begin() == "..") at.fail("$text path escapes the source directory");
    if (!fs::is_regular_file(file)) at.fail("expected a regular text file");

    std::ifstream input(file, std::ios::binary);
    if (!input) at.fail("cannot open " + key);

    std::string text(std::istreambuf_iterator<char>{input}, {});
    if (input.bad() || text.find('\0') != std::string::npos) at.fail("invalid text file " + key);
    return text;
}

std::string literal(const ExternalValue& value) {
    if (const auto* flag = std::get_if<bool>(&value)) return *flag ? "true" : "false";
    if (const auto* number = std::get_if<std::int32_t>(&value)) return std::to_string(*number);

    return quoteText(std::get<std::string>(value));
}

struct Operand {
    std::string name;
    std::string key;
    std::size_t end;
};

Operand operand(const std::string& text, std::size_t start, const Source& at) {
    const auto dot = text.find('.', start);
    const auto name = text.substr(start, dot - start);
    if (dot == std::string::npos || !identifier(name)) at.fail("expected $source.key");

    auto end = dot + 1;
    std::string key;
    if (end < text.size() && (text[end] == '"' || text[end] == '\'')) {
        std::istringstream input(text.substr(end));
        if (!(input >> std::quoted(key, text[end]))) at.fail("unclosed external key");
        end += static_cast<std::size_t>(input.tellg());
    } else {
        const auto stop = text.find_first_of(" \t()|+-*/%<>=!|", end);
        key = text.substr(end, stop - end);
        if (!symbol(key)) at.fail("expected an external key or quoted path");
        end += key.size();
    }
    if (key.empty()) at.fail("empty external key");

    return {name, key, end};
}

struct Reader {
    const Providers& providers;
    std::map<std::pair<std::string, std::string>, ExternalValue> captured;

    const ExternalValue& resolve(const Operand& source, const Source& at) {
        const auto& name = source.name;
        const auto& key = source.key;
        const auto id = std::make_pair(name, key);
        const auto prior = captured.find(id);
        if (prior != captured.end()) return prior->second;

        const auto provider = providers.find(name);
        if (provider == providers.end() && name != "text") at.fail("unknown external source $" + name);

        try {
            auto value = provider == providers.end() ? textFile(key, at) : provider->second(key, at);
            return captured.emplace(id, std::move(value)).first->second;
        } catch (const std::exception& error) {
            at.fail("cannot capture $" + name + "." + key + ": " + error.what());
        }
    }

    void expand(std::string& value, std::string& original, const Source& at) {
        if (value.find('$') == std::string::npos) return;

        std::string result;
        std::size_t start = 0;
        bool quoted = false;
        for (std::size_t i = 0; i < value.size();) {
            const char c = value[i++];
            if (quoted && c == '\\' && i < value.size()) {
                ++i;
                continue;
            }
            if (c == '"') quoted = !quoted;
            if (quoted || c != '$') continue;

            if (i >= 2 && std::string(" \t(|#+-*/%<>=!").find(value[i - 2]) == std::string::npos) {
                at.fail("expected a separator before $");
            }
            result += value.substr(start, i - 1 - start);
            const auto source = operand(value, i, at);
            i = source.end;

            if (i < value.size() && std::string(" \t)|+-*/%<>=!").find(value[i]) == std::string::npos) {
                at.fail("expected a separator after external key");
            }
            result += literal(resolve(source, at));
            start = i;
        }

        if (!start) return;
        original = value;
        value = result + value.substr(start);
    }

    void notes(Annotations& entries) {
        for (auto& note : entries) expand(note.value, note.original, note.at);
    }

    void fields(std::vector<Binding>& bindings) {
        for (auto& field : bindings) {
            expand(field.value, field.original, field.at);
            notes(field.annotations);
            fields(field.entries);
        }
    }
};

} // namespace

std::string captureExpression(std::string text, const Source& at, const Providers& providers) {
    Reader reader{providers};
    std::string original;
    reader.expand(text, original, at);
    return text;
}

void capture(Document& document, const Providers& providers) {
    Reader reader{providers};
    for (auto& item : document) {
        reader.notes(item.annotations);
        reader.fields(item.bindings);
    }
}

} // namespace strix
