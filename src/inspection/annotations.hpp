// Expose authored notes and classification queries to hosts without adding fields or selectors to the World.
#pragma once

#include "runtime/world.hpp"

namespace strix::inspection {

struct Attachment {
    std::string path;
    Annotation note;
};

using Attachments = std::vector<Attachment>;

struct TagPredicate {
    expression::Function body;
    bool live;
};

TagPredicate tagPredicate(const World& world, const std::string& text);
bool tagExpression(const std::vector<std::string>& words);
bool annotationAddress(const std::string& word);
Attachments annotations(const World& world);
std::vector<std::string> annotationOwners(const World& world, const std::string& path);
Value annotation(const World& world, const std::string& address);
std::vector<std::string> tagged(const World& world, const std::string& expression);

} // namespace strix::inspection
