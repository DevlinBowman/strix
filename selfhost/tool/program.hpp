// Keep the linked functions and their catalog alive for every evaluation.
// A generation owns its graphs separately so the next rebuild can be compared.
#pragma once

#include "language/catalog.hpp"

namespace bootstrap {

using Sources = std::map<std::string, std::string>;

class Program {
public:
    explicit Program(strix::Module code, strix::Catalog definitions = {})
        : module(std::move(code)), catalog(std::move(definitions)) {}

    strix::Value call(const std::string& name, const std::vector<strix::Value>& arguments) const;
    std::size_t compareCode(const Program& other) const;
    std::size_t size() const { return module.functions.size(); }

private:
    strix::Module module;
    strix::Catalog catalog;
};

Sources readSources(const std::vector<std::string>& files);
Program native(const std::vector<std::string>& files);
strix::Ordered compile(const Program& compiler, const Sources& sources, const std::string& expression = {});
Program load(const strix::Ordered& graph);
strix::Value run(const Program& compiler, const Sources& sources, const std::string& expression);

} // namespace bootstrap
