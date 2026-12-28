// Evaluate linked graphs using the read capabilities supplied by the current host.
#pragma once

#include "language/functions/world_view.hpp"

#include <functional>

namespace strix {

struct Request;

using Lookup = std::function<const Instance&(const InstanceId&)>;

struct MutationValue {
    std::string field;
    Scalar proposed;
    std::vector<FieldRead> reads = {};
};

// A host decides membership against the same state as a function's reads.
struct UnmetMembership : Failure {
    explicit UnmetMembership(const std::string& detail, const Site& origin = {})
        : Failure({"UnsatisfiedRequirement", Phase::runtime, origin, detail}) {}
};

struct Evaluation {
    const Functions& functions;
    const Catalog& catalog;
    const Symbols& symbols;
    Lookup lookup = {};
    std::function<bool(const std::string&, const InstanceId&)> memberOf = {};
    std::function<std::optional<Scalar>(const std::string&, const InstanceId&)> derive = {};

    std::function<std::optional<InstanceId>(const InstanceId&, const std::string&)> relationship = {};
    std::function<std::optional<InstanceId>(const std::string&)> singleton = {};

    std::function<void(const std::string&, const std::vector<Value>&)> onCall = {};
    std::function<const WorldView&()> world = {};
    std::vector<FieldRead>* observed = nullptr;
    std::function<Evaluation()> provider = {};

    // Linking a local expression changes its names, never the World in which they resolve.
    Evaluation withSymbols(const Symbols& scope) const {
        return {functions, catalog, scope, lookup, memberOf, derive, relationship, singleton,
                onCall, world, observed, provider};
    }

    std::string typeOf(const Scalar& value, const Source& at) const;
    Reference selected(const std::string& name, const Source& at) const;
    const Definition* definition(const Reference& ref) const;
    std::map<std::string, std::optional<Reference>> namedRows(const Ordered& rows) const;
    Reference namedRow(const Ordered& rows, const std::string& key) const;
    bool provided(const Reference& ref) const;
    Value projectValue(const Request& input, const Location& target) const;
    Reference parent(const Scalar& owner) const;
    std::optional<Value> member(const Scalar& owner, const std::string& field, ReadSite site = {}) const;
    Value callValue(const std::string& name, const std::vector<Value>& arguments,
                    const std::vector<Deferred>& deferred = {}, std::vector<FieldRead>* reads = nullptr) const;
    Scalar call(const std::string& name, const std::vector<Scalar>& arguments,
                const std::vector<Deferred>& deferred = {}, std::vector<FieldRead>* reads = nullptr) const;
    Value evaluateValue(const expression::Function& body, const std::vector<Value>& arguments,
                        std::vector<FieldRead>* reads = nullptr, const std::vector<Deferred>& deferred = {}) const;
    std::vector<MutationValue> mutations(const expression::Function& body,
                                         const std::vector<Scalar>& arguments) const;
    using ReadStep = std::function<Value(const Evaluation&, expression::Slot)>;
    ReadStep steps(const expression::Function& body, const std::vector<Scalar>& arguments) const;
    Scalar evaluate(const expression::Function& body, const std::vector<Scalar>& arguments,
                    std::vector<FieldRead>* reads = nullptr, const std::vector<Deferred>& deferred = {}) const;

private:
    std::optional<Value> lookupMember(const Scalar& owner, const std::string& field) const;
};

} // namespace strix
