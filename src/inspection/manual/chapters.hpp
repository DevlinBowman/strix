// Offer stable title lookup and a numbered index for the built-in guides.
#pragma once

#include <string>
#include <vector>

namespace strix::inspection::manual {

struct Chapter {
    std::string number;
    std::string book;
    std::string title;
    std::string text;
};

const std::vector<Chapter>& chapters();
std::string contents(const std::string& book = {});
std::string lookup(const std::string& topic, bool search = false);
std::string operation(const std::string& name);

} // namespace strix::inspection::manual
