// Keep definitions, first uses and requirements in one index for a source set.
// A universe supplies its native names and the requirements implied by its rules.
#pragma once

#include "language/diagnostics/diagnostic.hpp"

#include <functional>
#include <map>
#include <optional>
#include <utility>

namespace strix {

struct Use {
    std::string owner;
    std::string site;
    std::string token;
    Source at;
    bool call = false;
    bool shared = false;
    bool property = false;
};

using Trace = std::vector<Use>;

// Resolve an identity once, then traverse fields relative to that identity.
struct Address {
    enum class Kind { definition, instance, local, unresolved };
    Kind kind;
    std::string root;
    std::vector<std::string> fields;
};

bool addressPath(const std::string& path, bool relative = false);
using NameTest = std::function<bool(const std::string&)>;

struct Symbol {
    bool declared = false;
    std::string declaredBy;
    std::string instanceOf;
    std::string universe;
    bool supplied = false;
    std::vector<Use> users;
    std::vector<Expectation> expected;
    std::optional<Diagnostic> issue;
    std::optional<std::pair<std::string, Use>> blockedBy;

    bool defined() const { return declared || !universe.empty(); }
    bool ready() const { return defined() && !issue && !blockedBy; }
};

using ExternalTypes = std::map<std::string, std::string>;
using NativeNames = std::map<std::string, std::string>;
enum class ExternalBindings { data, expressions };

class Symbols {
public:
    explicit Symbols(const NativeNames& native = {});
    void observe(const Declaration& item, ExternalBindings bindings);
    void declareQuery(const std::string& name) { entries[name].declared = true; }
    void output(const Declaration& item, const Binding& binding, bool peer);
    const std::string& origin(const std::string& name) const;
    void resolve();
    void supply(const std::string& role, const Symbols& provider);
    Layer layer = Layer::world;
    void block(const std::string& name, std::string detail, const Source& at,
               const std::string& site, const std::string& type);
    void block(const std::string& name, Diagnostic issue);
    std::optional<Diagnostic> diagnostic(const std::string& name) const;
    void explain(Diagnostic& finding, const std::string& owner, const std::string& site) const;
    void expect(const std::string& name, Expectation expectation);

    const auto& external() const { return roles; }
    const auto& all() const { return entries; }
    const Symbol* find(const std::string& name) const;
    Address address(const std::string& name, const NameTest& local = {}, const NameTest& live = {}) const;
    void propertyRead(const std::string& name, Use use);
    void instanceRead(const std::string& name, const Use& use);
    std::vector<Trace> traces(const std::string& target, const Symbols* consumer = nullptr) const;
    void require(const std::string& name) const;
    std::string problem(const std::string& name) const;

    void reference(const std::string& owner, const std::string& key,
                   const std::string& token, const Source& at, bool call = false);

private:
    std::optional<Diagnostic> finding(const std::string& name, std::string& route) const;
    struct Messages {
        Layer scope = Layer::world;
        std::string parent;
        Annotations notes;
        std::map<std::string, Annotations> bindings;
    };
    std::map<std::string, Messages> messages;
    void indexMessages(const std::string& owner, const Declaration& item);
    ExternalTypes roles;
    std::map<std::string, Symbol> entries;
};

std::string subject(const Declaration& item);

} // namespace strix
