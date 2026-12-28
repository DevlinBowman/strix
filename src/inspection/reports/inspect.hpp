// Format declarations, instances and evidence from the World for any text client.
#pragma once

#include "inspection/catalog.hpp"

namespace strix {

struct InputRecord;

// Stack views indent the same source and can follow its actual binding keys
// as rows are written. Ordinary source and state output need no decoration.
struct SourceLayout {
    std::string indent;
    std::function<void(const std::string&)> field;
    const Declarations* declarations = nullptr;
};

std::string instanceHead(const InstanceId& id, const std::string& definition);
std::string declarationHead(const Declaration& item);
void source(std::ostream& out, const Declaration& item, const SourceLayout& layout = {});
const Binding* inlineRows(const SourceLayout& layout, const std::string& owner, const std::string& key, const Value& value);
void sourceRows(std::ostream& out, const Binding& field, const SourceLayout& layout);
void inspect(std::ostream& out, const InstanceId& id, const Instance& object,
             const SourceLayout& layout = {});
void inspectField(std::ostream& out, const World& world, const InstanceId& id, const std::string& key);
void inspect(std::ostream& out, const World& world, const InstanceId& id);
void inspect(std::ostream& out, const World& world);
void inspect(std::ostream& out, const Rulebook& rules, const std::string& name);
void inspectUniverse(std::ostream& out, const Rulebook& rules, const std::string& name);
void inspectOpening(std::ostream& out, const Declaration& request);
void printField(std::ostream& out, const std::string& key, const Value& value,
                bool changed, const SourceLayout& layout, const Binding* rows = nullptr);
void requirements(std::ostream& out, const Rulebook& rules, const std::string& name);
void inspect(std::ostream& out, const World& world, const std::string& name, const InstanceId& id);
void expectation(std::ostream& out, const Expectation& use, const std::string& model = {});
enum class References { direct, transitive };
void describe(std::ostream& out, const Symbols& symbols, const std::string& name,
              const Declarations& declarations, const Symbols* consumer = nullptr,
              References references = References::transitive);
bool showRelationships(std::ostream& out, const World& world, const InstanceId& id);
void printFacts(std::ostream& out, const Facts& facts);
void printOutput(std::ostream& out, const Value& value, bool newline);
void printScalar(std::ostream& out, const Scalar& value);
void printResult(std::ostream& out, const Scalar& result);
std::string liveContext(const Rulebook& rules, const inspection::Links& links);
void signature(std::ostream& out, const expression::Function& function, bool openResult,
               const Rulebook* rules = nullptr);
void showArguments(std::ostream& out, const expression::Function& body,
                   const std::vector<Scalar>& values, std::size_t offset);
void observation(std::ostream& out, const InstanceId& subject, const FieldRead& read);
void inspect(std::ostream& out, const Change& change);
void movementWrites(std::ostream& out, const Movement& movement);
void steps(std::ostream& out, const Composition& composition);
void preview(std::ostream& out, const Preview& result, bool detailed = false);
void preview(std::ostream& out, const World& world, const std::string& action, const InstanceId& id);
void issues(std::ostream& out, const World& world);

} // namespace strix
