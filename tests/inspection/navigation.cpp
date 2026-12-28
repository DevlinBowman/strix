// Follow the same subject through browsing, commands and changes in
// membership. Only an explicit preview should require confirmation.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace strix;
using namespace strix::browser;
using namespace inspection_test;

static void outcomes(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);

    std::ostringstream out;
    snapshot(out, world);
    includes(out.str(), R"(    :: Player _
    ;   Ada ^Player
    ;   Bea ^Player
    ::  Vitality ^Filter
    ^    Alive
    ::    Wounded ^Filter
    ::     Heal ^Action
    ::    RemainingLife -> ^Integer
    ^    Critical
    ^    Dead
    ::  Hit ^Action
    ::  Revive ^Action
    ::  VitalityOf -> _
)");

    press(model, "/^Filter\n");
    check(model.rows.size() == 5, "search lost outcomes of the shared filter");
    check(model.current()->target.name == "Vitality", "missing shared decision");
    for (const auto& row : model.rows) check(row.depth == 0, "orphaned search indentation");
    press(model, "j");
    for (const auto* name : {"Alive", "Critical", "Dead"}) {
        const auto* row = model.current();
        check(row && row->target.name == name, "lost outcome identity");
        includes(frame(model), ":: Vitality ^Filter");

        press(model, "\n");
        check(model.trail(80) == std::string("^") + name, "lost outcome in the trail");
        press(model, "hj");
    }
}

static void hierarchy() {
    World world(compile(parse(R"(:: Distance -> ^Integer
    ; first : ^Hand
    ; second : ^Hand
    -> 0
:: Hand ^OwnedZone
:: Zone _
:: SharedZone ^Zone
:: OwnedZone ^Zone
; _ ^Hand
; pending ^Missing
)")));
    world.create("Hand");
    auto model = browserFor(world);

    check(model.rows.size() == 7, "lost a pending request or included a generated instance");
    check(model.current()->target.name == "Zone", "standalone helper displaced the root type");
    check(model.rows.back().target.name == "Distance", "assigned a helper to just one of its subjects");
    const auto tree = frame(model, 48, 14);
    includes(tree, "\n- :: Zone _");
    includes(tree, "\n  ::  SharedZone ^Zone");
    includes(tree, "\n- ::  OwnedZone ^Zone");
    includes(tree, "\n- ::   Hand ^OwnedZone");
    includes(tree, "\n  ;     _ ^Hand");
    includes(tree, "\n" + std::string(48, ' ') + "\n  ;  pending ^Missing");
    includes(tree, "\n" + std::string(48, ' ') + "\n  :: Distance ->");

    std::ostringstream out;
    snapshot(out, world);
    includes(out.str(), "    ;     _ ^Hand\n\n    ;  pending ^Missing\n\n    :: Distance");

    model.key(pageDown, 5);
    check(model.current()->target.kind == Kind::opening && model.current()->depth == 3, "paged over a row");
    press(model, "j");
    check(model.current()->target.name == "pending", "selected a separator");
    includes(frame(model, 48, 10), "\n  ;  pending ^Missing");
    press(model, "G");
    includes(frame(model, 48, 10), "\n  :: Distance ->");

    press(model, "/; _\nh");
    const auto opening = model.current()->target;
    check(opening.kind == Kind::opening && model.current()->depth == 3, "lost nested opening after search");
    press(model, "\nh");
    check(model.current()->target == opening, "return lost the anonymous opening");
    press(model, "iw");
    check(model.current()->target == opening && model.current()->depth == 3, "tab switch lost nested row");
}

static void anonymousStates() {
    World world(compile(parse(R"(:: _ ^Filter
    is : ^Player
    Alive : Life > 0
    Dead : else
:: Player _
    Life : ^Integer
)")));
    auto model = browserFor(world);

    check(model.rows.size() == 3, "published an anonymous decision");
    includes(frame(model), "\n  ^   Alive");
    includes(frame(model), "\n  ^   Dead");
}

static void follow(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);
    includes(frame(model), "w World");
    excludes(frame(model), "Declarations");

    press(model, "w/Bea\n");
    check(model.current()->target == Target{Kind::opening, "Bea"}, "lost opening");
    press(model, "hi");
    check(model.current()->target == Target{Kind::instance, "Bea"}, "changed subject switching to live");
    press(model, "w");
    check(model.current()->target == Target{Kind::opening, "Bea"}, "did not return to Bea's opening");
    press(model, "\t");
    check(model.cursor.section == Section::universe, "next section");
    model.key(backTab, 19);
    check(model.cursor.section == Section::world, "previous section");

    press(model, "aj\n\n");
    includes(frame(model), "Actions / :: Heal ^Action / ; Bea ^Player");
    includes(frame(model), "Links from ; Bea ^Player");
    press(model, ":Hit Ada\nh");
    check(model.current()->target == Target{Kind::instance, "Bea"}, "new target displaced Bea on return");
    check(model.cursor.index == 1, "missed newly eligible target");
    press(model, "j");
    check(model.current()->token == "^Wounded", "first reference after eligible subjects");
    press(model, "\n");
    includes(frame(model), ":: Heal ^Action / :: Wounded ^Filter");
}

static void results(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);
    press(model, "i:Hit Ada\n:Hit Ada\n:Heal Ada\n");
    const auto shown = frame(model, 80, 24);
    includes(shown, ";   Bea ^Player");
    includes(shown, "Heal Ada : false");
    includes(shown, "* Life : 0");
    includes(shown, "where : Life < FullLife");
    includes(shown, "Alive : Life > 0");
    includes(shown, "FullLife : ^Integer");
    includes(shown, "Space/Esc Close");

    press(model, "j");
    check(model.current()->target.name == "Bea", "first movement after a refusal was swallowed");
    excludes(frame(model), "Heal Ada : false");
    press(model, "; Ada\n");
    includes(frame(model), "* Life : 0");
    press(model, "@Heal Bea\n");
    includes(frame(model), "Heal Bea : true");
    press(model, "/Ada\n\n");
    check(model.cursor.focus == Target{Kind::instance, "Ada"}, "could not search and open from a result");
    press(model, ":Heal Bea\n");
    check(model.key('q', 21), "result intercepted quit");
}

static void scrolling(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);
    press(model, ":Heal Ada\n");
    const int height = pageSize(model.mode, 12);
    const int last = draw(model, 50, 12, [](int, int, const std::string&, Style) {});
    check(last > 0, "long result not scrollable");
    model.key(pageDown, height, last);
    model.key(pageDown, height, last);
    includes(frame(model, 50, 12), "FullLife : ^Integer");
    model.key(pageUp, height, last);
    model.key(pageUp, height, last);
    includes(frame(model, 50, 12), "Heal Ada : false");

    press(model, " ");
    check(model.mode == Mode::list, "Space did not return to the list after the result");
    press(model, "a\np");
    check(model.mode == Mode::confirm, "missing preview");
    press(model, "w:;@\t\n");
    check(model.mode == Mode::confirm, "navigation bypassed confirmation");
    press(model, "\033");
    check(!world.instance({"Ada"}).changed(), "preview applied without consent");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        const auto game = duelFixture(std::string(argv[1]));
        outcomes(game);
        hierarchy();
        anonymousStates();
        follow(game);
        results(game);
        scrolling(game);
    });
}
