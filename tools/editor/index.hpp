// Project linked Strix declarations and operand slots onto byte ranges.
// A scope keeps universe helpers separate from names visible to the world.
#pragma once

#include "application/project/project.hpp"
#include "language/rules/rules.hpp"

namespace strix::editor {

using Lines = std::map<std::string, std::vector<std::string>>;
using Overlays = std::map<std::string, std::string>;

struct Span {
    Source at;
    std::size_t start = 0;
    std::size_t length = 0;
};

struct Sources {
    Lines lines;
    Overlays edits;
    bool reportFiles = true;

    void readEdits();
    ProjectInput input();
    Document load(const std::vector<std::string>& paths);
    const std::string& line(const Source& at) const;
    Span key(const Source& at, const std::string& name) const;
    void error(const std::exception& error, Source fallback) const;
};

void locateDefinitions(const std::filesystem::path& executable);
void diagnostic(const Span& site, const std::string& message);
void callSite(const Span& site);
void link(const Span& use, const Span& target);
void describeSymbol(const Span& site, const std::string& kind, const std::string& name,
                    const std::string& owner = {}, const std::string& type = {});

struct Index {
    const Sources& source;
    const Rulebook* rules = nullptr;
    std::map<std::string, Span> names = {};

    void builtins(bool supplied);
    void describe(const Document& items, const strata::Universe* supplied = nullptr) const;
    void declare(const Document& items);
    void outputs();
    void bindings(const Document& items, const strata::Universe* universe = nullptr) const;
    void expressions(const Functions& bodies) const;
    void issues(const Symbols& symbols) const;
    void reference(const Span& site, const std::string& name) const;
    void field(const Span& site, const std::string& base, const std::string& name, bool live) const;
};

} // namespace strix::editor
