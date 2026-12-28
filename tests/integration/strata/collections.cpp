// Verify that implicit membership depends on the selected Universe across
// linking, opening, discovery, projected writes and captured evidence.
#include "application/session/session.hpp"
#include "check.hpp"
#include "compiler/compile.hpp"
#include "language/sequences/combine.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static const auto storage = R"(:: Storage ^CollectionPolicy
    base : Bin
    shared : Common
    owned : Personal
    opening : Initial
    location : Container
)";

static void ordinaryNames() {
    const auto source = parse(R"(:: Zone _
:: SharedZone ^Zone
:: OwnedZone ^Zone
:: Shelf ^SharedZone
    Opening : ^Integer
:: Bag ^OwnedZone
:: Item _
; shelf ^Shelf
    Opening : 7
; item ^Item
)");

    const auto custom = std::make_shared<strata::Universe>(parse(storage));
    for (const auto& provider : std::vector<UniverseSource>{{}, custom}) {
        const World world(compile(source, provider));
        const auto& catalog = world.rules().catalog;
        check(world.zones().all().empty(), "ordinary declarations opened a collection");
        check(!catalog.read("Item", "Location").provided, "implicitly provided Location");
        check(!catalog.read("Item", "Bag").provided, "implicitly provided an owned collection");
    }
}

static World workshop() {
    const auto source = parse(R"(:: Bin _
:: Common ^Bin
:: Personal ^Bin
:: Inbox ^Common
    Initial : ^Item
:: Outbox ^Common
:: Pocket ^Personal
:: Item _
:: Move _
:: Actor _
    Shift : @Move
; input ^Inbox
    Initial : @Item
; output ^Outbox
; piece ^Item
; person ^Actor
)");
    const auto provider = std::make_shared<strata::Universe>(parse(storage));
    World world(compile(source, provider));
    world.bindTransfer("Move", {"Inbox", "Outbox", Transfer::Pick::first});
    return world;
}

static void configured() {
    auto world = workshop();
    const auto& catalog = world.rules().catalog;
    check(catalog.read("Item", "Container").provided, "missing membership contract");
    check(!catalog.read("Item", "Location").provided, "hard-coded reverse link");
    check(catalog.read("Actor", "Pocket").provided, "missing owned family");

    const auto query = [&](const std::string& text) { return world.answer(request(text)); };
    const auto pocket = world.create("Pocket");
    world.openZone(InstanceId{"person"}, pocket);
    check(query("@person.Pocket") == Value{pocket}, "lost owned collection");
    check(query("@piece.Container") == Value{InstanceId{"input"}}, "missing opening member");
    check(query("? _.Container -> @input") == Value{InstanceList{{"piece"}}}, "missing reverse link");

    session::submit(world, "move : [@person.Shift]");
    const auto preview = query("move ?changes");
    const auto& rows = std::get<Ordered>(preview);
    check(rows.size() == 1, "expected a single membership change");
    const auto row = sequence::unpack(rows.front());
    check(std::get<Ordered>(row).at(2) == Scalar{Atom{"Container"}}, "wrong relationship in evidence");
    check(query("@piece.Container") == Value{InstanceId{"input"}}, "preview changed membership");

    session::submit(world, "! move -> moved");
    check(query("moved ?changes") == preview, "recorded evidence disagreed with preview");
    check(query("@piece.Container") == Value{InstanceId{"output"}}, "transfer lost reverse link");
}

static void refusal() {
    auto world = workshop();
    world.extend(parse(":: Stays ^Invariant\nis : ^Item\nwhere : Container == @Inbox\n"));

    for (const auto mode : {Execution::preview, Execution::apply}) {
        try {
            world.perform({"person"}, "Shift", {}, mode);
            throw std::runtime_error("ignored projected membership");
        } catch (const Failure& failure) {
            check(failure.diagnostic.type == "InvariantViolation", failure.what());
            check(world.zones().containing({"piece"})->id.name == "input", "refusal leaked a move");
        }
    }
}

static void invalidPolicies() {
    rejects([] { strata::Universe empty(parse(":: Empty ^CollectionPolicy")); },
            "test:1: missing base on Empty");
    rejects([] { strata::Universe two(parse(std::string(storage) + ":: Other ^Storage\n")); },
            "test:1: expected one collection policy per Universe");

    rejects([] { strata::Universe empty(parse(":: CollectionPolicy _")); },
            "test:1: missing base on CollectionPolicy");
    rejects([] { strata::Universe wrong(parse(":: CollectionPolicy _\n    base : ^String")); },
            "test:2: expected ^Atom for CollectionPolicy.base");

    auto repeated = std::string(storage);
    repeated.replace(repeated.find("Common"), 6, "Personal");
    rejects([&] { strata::Universe duplicate(parse(repeated)); },
            "test:1: expected distinct base, shared and owned collection types");
}

int main() {
    return verify([] {
        ordinaryNames();
        configured();
        refusal();
        invalidPolicies();
    });
}
