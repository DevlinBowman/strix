// Test discovery, refusal and resolution through the same public world an author
// inspects. The action's original use sites survive additions to a live match.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"

using namespace strix;

static std::string view(const World& world, const std::string& name) {
    std::ostringstream out;
    inspect(out, world.rules(), name);
    return out.str();
}

static void includes(const std::string& text, const std::string& part) {
    check(text.find(part) != std::string::npos, "missing '" + part + "' in\n" + text);
}

static void sentry(const std::string& path) {
    const auto setup = readFiles({path + "/sentry.strix"});
    const auto addition = readFiles({path + "/operative.strix"});

    const auto original = compile(setup);
    World world(original);
    const auto before = view(world, "Operative");
    includes(before, "Status       Undefined");
    includes(before, "Morale : ^Integer");
    includes(before, "Movement : ^Integer");
    includes(before, "Suppress.change " + path + "/sentry.strix:12");
    includes(before, "target : ^Operative    # " + path + "/sentry.strix:11");
    includes(before, "Sentry\n                Ability\n                    Suppress");
    includes(before, "Operative [undefined]");
    includes(view(world, "Action"), "Native (Strix)");

    const auto& tower = world.instance({"tower"});
    check(get<Reference>(tower.fields, "Ability").name == "Suppress", "lost action identity");
    rejects([&] { world.find("Operative"); }, "Operative [undefined]");
    rejects([&] { world.preview("Suppress", {"tower"}); }, "Suppress.target -> ^Operative [undefined]");
    rejects([&] { world.apply("Suppress", {"tower"}); }, "Suppress.target -> ^Operative [undefined]");
    check(get<Number>(tower.fields, "Charge") == 2, "blocked action wrote state");

    world.apply("Recharge", {"tower"});
    const auto extra = world.create("Sentry");
    world.extend(addition);

    includes(view(world, "Operative"), "Morale : ^Integer [satisfied]");
    check(get<Number>(world.instance({"tower"}).fields, "Charge") == 3, "opening replayed");
    check(world.instance(extra).definition == "Sentry", "lost a generated ID");
    check(world.create("Sentry").name == "i2", "lost ID sequence");
    world.apply("Suppress", {"scout"});
    world.apply("Mobilize", {"scout"});
    const auto& scout = world.instance({"scout"});
    check(get<Number>(scout.fields, "Morale") == 5, "new target could not be suppressed");
    check(get<Number>(scout.fields, "Movement") == 3, "new target could not be mobilized");
    check(view(World(original), "Operative") == before, "changed another rulebook");

    World reversed(compile(readFiles({path + "/operative.strix", path + "/sentry.strix"})));
    reversed.apply("Suppress", {"scout"});
    check(get<Number>(reversed.instance({"scout"}).fields, "Morale") == 5, "file order changed meaning");
}

static void partial(const std::string& path) {
    World world(compile(readFiles({path + "/sentry.strix"})));
    world.extend(parse(":: Operative _\n    Morale : ^Integer"));
    check(world.find("Operative").empty(), "a definition implicitly created an instance");
    const auto report = view(world, "Operative");
    includes(report, "Incomplete");
    includes(report, "Movement : ^Integer [missing]");
    includes(report, "Morale : ^Integer [satisfied]");

    world.extend(parse("; guard ^Operative\n    Morale : 6"));
    world.apply("Suppress", {"guard"});
    rejects([&] { world.apply("Mobilize", {"guard"}); },
            "Mobilize needs Operative.Movement : ^Integer [missing] at " + path + "/sentry.strix:16");
    check(get<Number>(world.instance({"guard"}).fields, "Morale") == 3, "unrelated action blocked");
}

static void delayed() {
    World world(compile(parse(R"(; _ ^Late
; i2 ^Known
:: Known _
:: Item ^Late
    Charge : 2
; held ^Item
)")));
    check(world.pending().size() == 2, "opening requests lost");
    check(world.create("Known").name == "i3", "reserved ID reused");
    rejects([&] { world.instance({"held"}); }, "; held -> ^Item -> ^Late [undefined]");
    rejects([&] { world.extend(parse(":: Late _\n    Charge : ^Integer")); },
            "test:1: missing Charge on i1");
    check(!world.rules().symbols.find("Late")->defined(), "failed addition changed the rulebook");
    check(world.pending().size() == 2 && world.instances().size() == 2, "failed addition changed population");

    world.extend(parse(":: Late ^Default\n    Charge : 3\n:: Default _\n    Charge : ^Integer"));
    check(world.pending().empty(), "requests did not resume");
    check(get<Number>(world.instance({"i1"}).fields, "Charge") == 3, "lost anonymous request");
    check(get<Number>(world.instance({"held"}).fields, "Charge") == 2, "lost model overrides");
}

static void filter() {
    World world(compile(parse(R"(:: Move ^Action
    target : ^Available
    change : Energy - 1
:: Available ^Filter
    is : ^Operative
    where : Energy > 0
:: Actor _
    Energy : ^Integer
; a ^Actor
    Energy : 1
)")));
    includes(view(world, "Operative"), "Move.change");
    rejects([&] { world.apply("Move", {"a"}); }, "Move.target -> ^Available.is -> ^Operative [undefined]");

    world.extend(parse(":: Operative ^Filter\n    is : ^Actor\n    where : Energy < 5"));
    world.apply("Move", {"a"});
    check(world.find("Available").empty(), "derived filter did not reevaluate");
    rejects([&] { world.apply("Move", {"a"}); }, "a not Available");
}

static void lateAction() {
    World world(compile(parse(R"(:: Unit _
    Skill : ^Action
:: Scout ^Unit
    Skill : @Watch
; scout ^Scout
)")));
    includes(view(world, "Watch"), "Skill : @Watch");
    check(world.pending().size() == 1, "untyped action was accepted");
    rejects([&] { world.extend(parse(":: Other ^Unit\n    Skill : @Action")); },
            "test:2: @Action does not satisfy ^Action");

    rejects([&] { world.extend(parse(":: Watch _")); }, "test:4: @Watch does not satisfy ^Action");
    check(world.pending().size() == 1, "wrong role replaced pending state");
    world.extend(parse(":: Watch ^Action\n    target : ^Unknown\n    change : Score + 1"));
    check(world.pending().empty(), "an identified action should satisfy a typed reference");
    rejects([&] { world.apply("Watch", {"scout"}); }, "Watch.target -> ^Unknown [undefined]");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing examples directory");
        sentry(argv[1]);
        partial(argv[1]);
        delayed();
        filter();
        lateAction();
    });
}
