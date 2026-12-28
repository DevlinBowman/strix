// Describe the next token in a terminal request. Suggestions carry insertion
// text separately from the instance, signature or value shown beside it.
#pragma once

#include "application/session/log.hpp"

namespace strix::completion {

struct Option {
    std::string word;
    std::string detail;
    bool more;
};

struct Menu {
    std::string prefix;
    std::string hint;
    std::vector<Option> items;

    bool accepts(const std::string& word) const;
    void add(const std::string& word, std::string detail = {}, bool more = false);
    void instance(const World& world, const InstanceId& id, bool more = false);
};

using Words = std::vector<std::string>;

Menu suggest(World& world, const InputLog& log, const std::string& line);
void operations(Menu& menu, World& world, const Words& words, bool preview = false);
void fields(Menu& menu, const World& world, const InstanceId& id, const std::string& root);
void addresses(Menu& menu, const World& world);
void context(Menu& menu, const World& world, const Words& words);
void helpTopics(Menu& menu, const World& world, const Words& words);
void parameter(Menu& menu, const World& world, const expression::Function& body, std::size_t index);

} // namespace strix::completion
