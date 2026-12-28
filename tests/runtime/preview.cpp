// Compare projected eligibility with actual changes in the duel and a second
// vocabulary. The same proposal guards both paths, including failed actions.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"

using namespace strix;

static void duel(const std::string& root) {
    World world(compile(duelFixture(root)));
    std::ostringstream out;
    preview(out, world, "Hit", {"Ada"});
    check(out.str() == "Hit Ada\n    Life : 10 -> 5\n    Wounded : false -> true\n"
                       "        Heal\n            target : ^Wounded\n", "wrong projected relationship");
    rejects([&] { world.preview("Heal", {"Ada"}); }, "Ada not Wounded");

    const auto hit = world.preview("Hit", {"Bea"});
    check(hit.membership.size() == 3, "missed a membership change");
    bool entersCritical = false;
    for (const auto& state : hit.membership) {
        if (state.selector == "Critical") {
            entersCritical = state.matches;
            check(state.actions == std::vector<std::string>{"Revive"}, "missed Revive on entering Critical");
            continue;
        }

        check(!state.matches, "a player at zero life stayed eligible");
        check(state.rejectedBy == "Alive", "lost the shared cause of two membership changes");
        if (state.selector == "Wounded") {
            check(state.actions == std::vector<std::string>{"Heal"}, "lost dependent action");
        } else {
            check(state.actions.empty(), "Hit remains available through Critical");
        }
    }

    check(entersCritical, "preview did not show the player entering Critical");
    check(get<Number>(world.instance({"Ada"}).fields, "Life") == 10, "preview changed Ada");
    check(get<Number>(world.instance({"Bea"}).fields, "Life") == 5, "preview changed Bea");
    check(world.find("Critical").empty(), "preview changed membership");
    world.apply("Hit", {"Bea"});
    check(get<Number>(world.instance({"Bea"}).fields, "Life") == std::get<Number>(hit.change.single().after), "wrong change");
    check(world.find("Wounded").empty(), "preview disagrees with selection");
    check(world.find("Critical") == std::vector<InstanceId>{{"Bea"}}, "missed new Critical membership");
    std::ostringstream second;
    preview(second, world, "Hit", {"Bea"});
    check(second.str().find("Hit\n            target : ^Alive | ^Critical") != std::string::npos,
          "lost the full target list on leaving Critical");
    world.apply("Hit", {"Bea"});
    check(!world.matches("Hit", {"Bea"}), "Dead still eligible for Hit");

    world.extend(parse("; Cy ^Player\nName : \"Cy\"\nLife : 3\nFullLife : 10\nWard : 0"));
    world.apply("Hit", {"Cy"});
    check(world.find("Dead") == std::vector<InstanceId>{{"Bea"}, {"Cy"}}, "negative Life missed Dead");
    check(world.applicable({"Cy"}) == std::vector<std::string>{"Dead", "Revive"}, "wrong Dead actions");
}

static void inherited() {
    World world(compile(parse(R"(:: Bin _
    Count : ^Integer
    Cost : ^Integer
:: Red ^Bin
    Count : 1
    Cost : 4
:: InStock ^Filter
    is : ^Bin
    where : Count > 0
:: Cheap ^Filter
    is : ^InStock
    where : Cost < 10
:: Buy ^Action
    target : ^Cheap
    change : Count - 1
:: Missing ^Action
    target : ^Cheap
    change : Rating + 1
:: Exceeds ^Action
    target : ^Bin
    change : Count + 2147483647
; box ^Red
)")));
    const auto result = world.preview("Buy", {"box"});
    check(result.membership.size() == 2, "parent condition failed to reach a child testing another field");
    const auto& child = result.membership.at(1);
    check(child.selector == "Cheap" && !child.matches, "wrong inherited eligibility");
    check(child.rejectedBy == "InStock", "misattributed a change to the price check");
    check(child.actions == std::vector<std::string>{"Buy"}, "included a blocked action");

    std::ostringstream text;
    preview(text, world, "Buy", {"box"});
    check(text.str().find("Cheap : true -> false\n        is : ^InStock") != std::string::npos,
          "missing source of an inherited change");
    rejects([&] { world.preview("Exceeds", {"box"}); }, "integer overflow on Count");
    rejects([&] { world.apply("Exceeds", {"box"}); }, "integer overflow on Count");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        duel(argv[1]);
        inherited();
    });
}
