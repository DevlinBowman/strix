// A world shares checked declarations while owning its instances and their IDs.
// Generated instances and authored ones have the same state and selection rules.
#pragma once

#include "frontend/requests.hpp"
#include "runtime/evidence.hpp"
#include "runtime/subjects/actions.hpp"
#include "runtime/subjects/subject.hpp"

#include <cstdint>
#include <random>
#include <stdexcept>

namespace strix {

enum class Projection { effects, world, admission };

class World : public WorldView {
public:
    explicit World(const Program& program, std::uint32_t seed = std::mt19937::default_seed);

    const Rulebook& rules() const { return *book; }
    const auto& instances() const { return objects; }
    const Instance& instance(const InstanceId& id) const;

    const auto& pending() const { return deferred; }
    const Declaration* openingRequest(const InstanceId& id) const;
    Address address(const std::string& name) const;
    Location resolve(const std::string& name, Resolution* evidence = nullptr) const;
    Derivation reader(const std::string& name) const;
    const auto& bindings() const { return names; }
    bool bound(const std::string& path) const;
    void bind(const std::string& name, const Request& request);
    void bind(const std::string& name, Derivation read);
    void bind(const Binding& entry);
    Value answer(const Request& request, CallTrace* trace = nullptr);
    using Iteration = std::function<void(World&, const Scalar&)>;
    std::size_t each(const Request& source, Execution mode, const Iteration& run);
    Scalar evaluate(const Binding& expression) const;
    Value evaluateValue(const Binding& expression, CallTrace* trace = nullptr,
                        const Scalar* current = nullptr) const;
    void extend(Document additions);

    const Zones& zones() const { return locations; }
    void openZone(std::optional<InstanceId> owner, const InstanceId& zone, std::vector<InstanceId> members = {});
    void beforePerformance(std::function<void(const World&)> check) { admission = std::move(check); }
    const Transfer* transfer(const std::string& name) const;
    void bindTransfer(const std::string& name, Transfer transfer);
    std::map<std::string, const Transfer*> transfersFrom(const InstanceId& zone, const InstanceId& member) const;
    const Reference& assigned(const InstanceId& actor, const std::string& slot) const;
    Invocation preview(const ActionRequest& input, Projection scope = Projection::effects) const;
    std::vector<FieldRead> reads(const ActionRequest& input) const;
    Invocation apply(const ActionRequest& input, const std::string& result = {});
    Performance perform(const InstanceId& actor, const std::string& slot,
                        const std::optional<InstanceId>& target, Execution mode,
                        const std::vector<Scalar>& arguments = {});

    InstanceId instantiate(const Declaration& request);
    InstanceId create(const std::string& definition);
    std::vector<InstanceId> find(const std::string& name) const;
    bool matches(const std::string& name, const InstanceId& subject) const;
    std::string state(const std::string& property, const InstanceId& subject) const;
    Facts facts(const Question& query, ReadSite site = {}) const;
    Relationships relationships(const InstanceId& subject) const;
    std::vector<std::string> applicable(const InstanceId& subject) const;
    Eligibility eligibility(const std::string& name, const InstanceId& subject) const;
    Preview preview(const std::string& action, const InstanceId& subject,
                    const std::vector<Scalar>& arguments = {}) const;
    Value callValue(const std::string& name, const std::vector<Value>& arguments = {}) const;
    Scalar call(const std::string& name, const std::vector<Scalar>& arguments = {}) const;
    Observation observe(const std::string& name, const std::vector<Scalar>& arguments = {}) const;
    CallTrace trace(const std::string& name, std::vector<Scalar> arguments) const;
    Change apply(const std::string& action, const InstanceId& subject,
                 const std::vector<Scalar>& arguments = {});

private:
    friend class Batch;
    void check(const Application& request, const Source& at) const override;
    Value inquire(const Application& request, const std::string& query, const Source& at) const override;
    Value after(const Application& request, const Source& at, const Read& read) const override;
    Value related(const std::optional<Scalar>& source, const std::string& path,
                  const std::optional<Scalar>& target, ReadSite site) const override;
    Number count(const Value& value, const Source& at) const override;
    Invocation advance(const ActionRequest& input, Execution mode);
    void validate(const Evaluation& projected, const std::string& change = {}) const;
    void attachZone(std::optional<InstanceId> owner, const InstanceId& zone, std::vector<InstanceId> members);
    void openSharedZones();
    struct Staged {
        std::map<InstanceId, Instance> records;
        std::unique_ptr<World> successor;
    };
    std::unique_ptr<World> ordered(Change& change, Execution mode) const;
    Staged stage(std::vector<Assignment>& writes, const std::string& origin,
                 Preview* report = nullptr, const Movement* movement = nullptr) const;
    void commit(Staged& staged, const Movement* movement = nullptr);
    Performance project(const ActionRequest& input, Execution mode, Staged& pending) const;
    Evaluation evaluation(std::vector<Eligibility>* decisions = nullptr) const;
    Evaluation contextFor(Eligibility* record = nullptr) const;
    Change propose(const std::string& action, const InstanceId& subject,
                   const std::vector<Scalar>& arguments) const;
    Preview project(const std::string& action, const InstanceId& subject,
                    const std::vector<Scalar>& arguments, Execution mode, Staged& pending) const;
    InstanceId allocate(const Declaration& request);
    InstanceId realize(const Declaration& request);
    void open(std::size_t first);
    Document extensionSource(Document additions) const;
    void install(Program program);

    RelationshipEndpoint endpoint(const std::string& token, const Source& at) const;
    Question question(const Binding& binding) const;
    Value answers(const Question& query, ReadSite site = {}) const;
    Subject ask(const Question& query, const Request& input, bool iterate);
    Subject identify(const Address& path) const;
    Locator locator(const std::string& name) const;
    Location locate(const Subject& subject, const std::string& name, Resolution* evidence = nullptr) const;
    InlineExpression computation(const Binding& expression, const Scalar* current = nullptr) const;
    Value compute(const InlineExpression& plan, CallTrace* trace = nullptr) const;
    InlineExpression predicate(Symbols& symbols, const std::string& selector,
                              const std::string& model, const Binding& filter) const;
    std::vector<Deferred> defer(const InlineExpression& test) const;
    void checkName(const std::string& name) const;
    Subject sequenceRequest(Value values, const Request& input, Derivation source = {});
    InstanceList members(const Population& population) const;
    InstanceId select(const Lowest& query) const;
    Subject prepare(const Request& input, bool iterate = false, CallTrace* trace = nullptr);
    Subject populationRequest(Population source, const Request& input);
    Value projectSubject(const Request& input) const;
    void bindOpening(const std::vector<Binding>& bindings);

    std::mt19937 draws;
    std::map<std::string, Subject> names;
    Document opening;
    struct Origin {
        std::size_t index;
        bool authored;
    };
    std::map<InstanceId, Origin> opened;
    std::map<InstanceId, std::size_t> deferred;
    std::shared_ptr<const Rulebook> book;
    std::map<InstanceId, Instance> objects;
    std::size_t sequence = 0;
    Zones locations;
    std::map<std::string, Transfer> transfers;
    std::function<void(const World&)> admission;
    std::shared_ptr<std::vector<FieldRead>> readLog;
};

} // namespace strix
