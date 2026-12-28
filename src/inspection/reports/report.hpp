// Share rendered evidence and instance displays across interactive hosts without terminal I/O.
#pragma once

#include "runtime/subjects/invoke.hpp"
#include <functional>

namespace strix {

struct InputRecord;

using ShowInstance = std::function<void(std::ostream&, const InstanceId&)>;

enum class Emphasis { plain, dependency, failure, skipped, observed, passed };

// Styling travels beside the source. A pipe receives the same text without
// terminal escapes, and wrapping never changes which binding was decisive.
struct Report {
    std::string text;
    std::map<int, Emphasis> lines = {};

    Emphasis emphasis(int line) const {
        const auto found = lines.find(line);
        return found == lines.end() ? Emphasis::plain : found->second;
    }
};

std::string parameters(const Rulebook& rules, const std::string& name);
std::string callSignature(const Rulebook& rules, const std::string& name);
Report trace(const Eligibility& result);
Report trace(const Refusal& failure);
void showRelations(std::ostream& out, const World& world, const InstanceId& id);
void showSubject(std::ostream& out, const World& world, const ShowInstance& show, const InstanceId& id);
void showLive(std::ostream& out, const World& world, const ShowInstance& show, const InstanceId& id);
void inspectReference(std::ostream& out, const World& world, const ShowInstance& show, const std::string& name);
Report inspectContext(const World& world, const ShowInstance& show, const std::string& path,
                      const std::string& subject = {});
std::string zoneHead(const Zone& zone);
void showCollection(std::ostream& out, const World& world, const Zone& zone, bool comment = false);
void showZone(std::ostream& out, const Zone& zone, bool comment = false);
bool showZones(std::ostream& out, const World& world, const InstanceId& subject, bool comment = false);
std::string routeText(const Operation& operation);
void showEffect(std::ostream& out, const World& world, const ShowInstance& show,
                const Invocation& invocation, InputRecord* record);

} // namespace strix
