// A custom role uses different keys, a guard and a helper. The World
// deliberately uses both policy names for unrelated functions.
#include "compiler/compile.hpp"
#include "fixture.hpp"
#include "language/universe/universe.hpp"

using namespace bootstrap;

static World position(const std::string& root) {
    auto rules = std::make_shared<strata::Universe>(parse(R"(:: Adjustment _
    recipient : ^Selector
    amend : ^Mutation
    allowed : @Permit
    result : @Clamp

:: Permit -> ^Boolean
    admitted : ^Boolean
    -> admitted

:: Clamp -> ^Integer
    previous : ^Integer
    proposal : ^Integer
    -> Bound proposal

:: Bound -> ^Integer
    value : ^Integer
    ->
        if : value < 2
        then : 2
        else : value

:: SelectorFields -> + _
    -> ? ^Adjustment._ -> ^Selector

:: Assigned -> _
    -> ? @Adjustment.result -> _

:: AssignedResult -> ^Integer
    policy : Assigned
    -> policy 4 (-3)
)", "policies.strix"));

    const auto linked = rules->evaluation();
    const auto fields = linked.callValue("SelectorFields", {});
    check(std::get<Ordered>(fields).size() == 1, "the Universe could not match its own selector");
    const auto assigned = linked.call("Assigned", {});
    check(assigned == Scalar{Reference{"Clamp", false, Layer::universe}}, "the Universe lost its own policy");
    check(linked.call("AssignedResult", {}) == Scalar{2}, "could not call a policy before creating a World");

    World world(compile(parse(R"(:: Stock _
    Count : ^Integer

; pen ^Stock
    Count : 4

:: Take ^Adjustment
    recipient : ^Stock
    quantity : ^Integer
    amend : Count - quantity

:: Clamp -> ^Boolean
    flag : ^Boolean
    -> flag

:: Bound -> ^Integer
    value : ^Integer
    -> value + 10
)", "stock.strix"), rules));
    loadReaders(world, root);
    return world;
}

static void scope(World& world) {
    const Reference provider{"Clamp", false, Layer::universe};
    const auto stored = read(world, "? @Adjustment.result -> _");
    check(stored == Value{provider} && !(stored == Value{Reference{"Clamp"}}), "policy lost its owning module");
    check(read(world, "? _.result -> _") == Value{Facts{{Reference{"Adjustment"}, "result", provider}}},
          "open source skipped a policy");
    check(read(world, "? @Adjustment.result -> @Clamp") == Value{false}, "World declaration replaced a policy");
    check(read(world, "Clamp true") == Value{true} && read(world, "Bound 1") == Value{11}, "lost World scope");

    world.bind("policy", request("@Adjustment.result"));
    world.bind("signature", request("? ^Adjustment.result -> _"));
    check(read(world, "policy 4 (-3)") == Value{2}, "captured call changed scope");
    check(read(world, "CallPair @Adjustment (Adjustment.result ?key) 4 (-3)") == Value{2}, "row lost its callee");
    check(read(world, "Column (ContractOf policy) 2") == Value{Ordered{Atom{"previous"}, Atom{"proposal"}, Atom{"->"}}},
          "selected a World signature for a Universe policy");
    fails(world, "signature 4 (-3)", "InvalidOperand");
    fails(world, "policy 4", "InvalidArity");
    fails(world, "policy true 4", "IncompatibleType");
}

static void agreement(World& world) {
    const auto& native = world.rules().role("Take");
    check(native.guard == "allowed" && native.result == "result", "linker lost the guard or result");
    check(read(world, "Strata.PolicyRole true @Adjustment.allowed") == Value{Atom{"Guard"}},
          "the embedded classifier disagrees with a direct call");
    check(read(world, "Strata.PolicyRole true @Adjustment.result") == Value{Atom{"Result"}},
          "the classifier lost the policy behind a field");
    const auto slots = read(world, "SelectorSlots @Adjustment");
    check(slots == Value{Ordered{Atom{native.subject}}}, "Strix and the linker chose different selectors");
    check(read(world, "SubjectsOf @Take") == Value{Ordered{Reference{"Stock", true}}}, "wrong selected concept");
    check(read(world, "RoleSlots @Adjustment (? ^Action.change -> _)") == Value{Ordered{Atom{native.expression}}},
          "Strix and the linker chose different mutation bindings");

    for (const Number amount : {1, 4, 7}) {
        const auto preview = world.preview("Take", {"pen"}, {amount});
        const auto& write = preview.change.single();
        const auto answer = world.call("SettleProposal", {Reference{"Take"}, write.before, write.proposed});
        check(answer == write.after, "Strix did not reproduce the settlement used by the runtime");
    }
    check(read(world, "pen.Count") == Value{4}, "inspecting a role performed the action");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        auto world = position(argv[1]);
        scope(world);
        agreement(world);
    });
}
