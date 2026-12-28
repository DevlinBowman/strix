// Ask an authored multi-input action for every legal assignment. A known
// refusal carries evidence, while an unresolved or broken calculation must escape.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "discovery/operations/match.hpp"

#include <set>

using namespace strix;

static World position() {
    return World(compile(parse(R"(:: Player _
    Here : ^Boolean
    Leader : ^Boolean
:: Present ? ^Player and _.Here
:: Piece _
    ; Owner : ^Player
    Enabled : ^Boolean
    Number : ^Integer
:: Active ^Filter
    is : ^Piece
    where : Enabled
:: RequiresLeader ^Invariant
    is : ^Piece
    where : not Enabled or Owner.Leader
:: Assign ^Action
    target : ^Piece
    ; player : ^Present
    active : ^Boolean
    change : Owner = player | Enabled = active
:: Divide ^Action
    target : ^Piece
    divisor : ^Integer
    change : Number = Number / divisor
:: Retain -> + _
    ; piece : ^Piece
    ; player : ^Player
    active : ^Boolean
    + data : _
    -> data
; Ada ^Player
    Here : true
    Leader : true
; Bea ^Player
    Here : true
    Leader : false
; Cam ^Player
    Here : false
    Leader : true
; p ^Piece
    Owner : Ada
    Enabled : true
    Number : 4
)")));
}

static void choices(World world) {
    std::set<std::pair<std::string, bool>> allowed;
    std::size_t denied = 0;
    const auto accept = [&](const ActionRequest& request, const Invocation& result) {
        const auto& projection = std::get<Preview>(result.result.effect);
        check(projection.change.arguments == request.arguments, "lost the proposed inputs");
        check(projection.change.admission.subject == request.subject, "lost admission evidence");

        const auto player = std::get<InstanceId>(request.arguments.at(0));
        allowed.emplace(player.name, std::get<bool>(request.arguments.at(1)));
        return actions::Visit::next;
    };
    const auto reject = [&](const ActionRequest& request, const Failure& issue) {
        check(issue.diagnostic.type == "InvariantViolation", "wrong refusal category");
        check(issue.diagnostic.subject == "p", "missing invariant subject");
        check(request.arguments.at(0) == Scalar{InstanceId{"Bea"}}, "wrong refused player");
        check(std::get<bool>(request.arguments.at(1)), "wrong refused value");
        ++denied;
    };

    actions::match(world, {Operation{"Assign"}}, accept, reject);
    check(allowed == decltype(allowed){{"Ada", false}, {"Ada", true}, {"Bea", false}}, "wrong domain");
    check(denied == 1 && !world.instance({"p"}).changed(), "wrong refusal count or leaked preview");

    allowed.clear();
    actions::match(world, {{"Assign"}, InstanceId{"p"}, {InstanceId{"Bea"}}}, accept, reject);
    check(denied == 2 && allowed == decltype(allowed){{"Bea", false}}, "wrong partial search");
    check(!actions::match(world, {{"Assign"}, InstanceId{"p"}, {InstanceId{"Cam"}, false}}), "ignored membership");

    allowed.clear();
    actions::match(world, {{"Assign"}, {}, {std::nullopt, true}}, accept, reject);
    check(denied == 3 && allowed == decltype(allowed){{"Ada", true}}, "fixed final argument lost its effect");
}

static void projection(World world) {
    const InstanceId piece{"p"};
    const ActionRequest request{{"Assign"}, piece, {InstanceId{"Bea"}, false}};
    int admissions = 0;
    world.beforePerformance([&](const World&) { ++admissions; });

    const World& live = world;
    const auto result = live.preview(request, Projection::world);
    check(admissions == 1 && result.projected, "a projected read replayed the action");
    const auto& report = std::get<Preview>(result.result.effect);
    check(report.membership.size() == 1, "lost the membership change");
    const auto& change = report.membership.front();
    check(change.selector == "Active" && !change.matches && change.subject == piece, "wrong projection");
    check(live.matches("Active", piece) && !result.projected->matches("Active", piece), "leaked a write");

    world.apply(request);
    const auto& projected = result.projected->instance(piece);
    check(admissions == 2 && projected.fields == live.instance(piece).fields, "preview disagreed with application");

    world.apply({{"Divide"}, piece, {2}});
    check(get<Number>(projected.fields, "Number") == 4, "later changes reached a retained projection");
    check(get<Number>(live.instance(piece).fields, "Number") == 2, "failed to apply a later change");
}

template<class Run>
static void fails(Run run, const std::string& type) {
    try {
        run();
    } catch (const Failure& failure) {
        check(failure.diagnostic.type == type, "expected " + type + ", got " + failure.diagnostic.type);
        return;
    }
    throw std::runtime_error("lost " + type + " during enumeration");
}

static void errors(World world) {
    const InstanceId piece{"p"};
    fails([&] { actions::match(world, {{"Divide"}, piece}); }, "Indeterminate");
    fails([&] { actions::match(world, {{"Divide"}, piece, {0}}); }, "DivisionByZero");
    fails([&] { actions::match(world, {{"Assign"}, InstanceId{"missing"}}); }, "Undefined");
    fails([&] { actions::match(world, {{"Assign"}, piece, {true, true}}); }, "InvalidOperand");
    fails([&] { actions::match(world, {{"Assign", {"Ada"}}, piece}); }, "InvalidOperand");

    const ActionRequest request{{"Divide"}, piece, {2}};
    const auto consumer = [](const ActionRequest&, const Invocation&) -> actions::Visit {
        throw runtimeFailure("UnsatisfiedRequirement", "consumer failed");
    };
    rejects([&] { actions::match(world, request, consumer); }, "consumer failed");

    world.beforePerformance([](const World&) { throw std::runtime_error("host failed"); });
    rejects([&] { actions::match(world, request); }, "host failed");
    check(!world.instance(piece).changed(), "an error changed the World");
}

static void bounded(const World& world) {
    int examined = 0;
    const Derivation read = [&](const World&) {
        ++examined;
        return Ordered(50000, Scalar{1});
    };

    fails([&] { actions::collect(world, {Operation{"Assign"}}, "Retain", read); }, "EvaluationLimit");
    check(examined == 2, "search continued after exceeding the collection limit");
}

int main() {
    return verify([] {
        const auto world = position();
        choices(world);
        projection(world);
        errors(world);
        bounded(world);
    });
}
