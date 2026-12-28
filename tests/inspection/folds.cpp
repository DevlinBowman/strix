// Exercise folds by identity across search, tab switches and detail navigation.
// The live tree must preserve each member exactly once in collection order.
#include "compiler/compile.hpp"
#include "terminal.hpp"

#include <set>

using namespace inspection_test;

static void branches(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);
    const auto total = model.rows.size();
    const auto key = [&](int code) { model.key(code, 19); };

    key(left);
    check(model.rows.size() == 1, "collapse left descendants visible");
    includes(frame(model), "+ :: Player _");
    includes(frame(model), "Right Expand");
    key(right);
    check(model.rows.size() == total, "expand lost descendants");
    key(right);
    check(model.current()->target == Target{Kind::opening, "Ada"}, "did not select first child");
    key(left);
    check(model.cursor.index == 0, "did not return to parent");

    press(model, "/Vitality\nh");
    key(left);
    check(model.branch(model.cursor.index) == Branch::closed, "nested fold was lost");
    press(model, "g");
    key(left);
    key(right);
    press(model, "jjj");
    check(model.branch(model.cursor.index) == Branch::closed, "parent expansion forgot child fold");

    press(model, "[/Critical\nh");
    check(model.current()->target.name == "Critical", "search lost hidden match");
    check(model.rows.size() < total, "search reopened unrelated branches");
    press(model, "]");
    check(model.rows.size() == total, "expand all skipped nested rows");

    press(model, " [");
    check(model.mode == Mode::detail && model.cursor.index == 0, "fold lost detail selection");
    includes(model.overlay.text, ":: Player _");
    key(right);
    key(right);
    includes(model.overlay.text, "; Ada ^Player");
    press(model, " ");
    key(left);
    key(left);
    press(model, "i");
    check(model.current()->target == Target{Kind::instance, "Ada"}, "World fold affected Instances");
    key(left);
    press(model, "w");
    check(model.rows.size() == 1, "switching tabs forgot World fold");
}

static void instances() {
    World world(compile(parse(R"(:: Owner _
:: Pile _
:: Card _
:: Cell _
; Ada ^Owner
; first ^Card
; second ^Card
; A1 ^Cell
; B1 ^Cell
; pending ^Missing
)")));
    const auto pile = world.create("Pile");
    world.openZone(InstanceId{"Ada"}, pile, {{"second"}, {"first"}});
    auto model = browserFor(world);

    press(model, "i");
    check(model.current()->target.name == "Ada", "owner missing");
    model.key(right, 19);
    check(model.current()->target.name == pile.name, "owned collection missing");
    check(model.branch(model.cursor.index) == Branch::closed, "did not start with compact collections");
    model.key(right, 19);
    press(model, "j");
    check(model.current()->target.name == "second" && model.current()->depth == 2, "lost member order");
    press(model, "j");
    check(model.current()->target.name == "first", "missing second member");

    press(model, "]");
    std::set<std::string> seen;
    for (const auto& row : model.rows) {
        if (row.target.kind != Kind::instance) continue;
        check(seen.insert(row.target.name).second, "instance appeared twice");
    }
    check(seen.size() == world.instances().size(), "lost generated instances");
    check(model.rows.back().target.kind == Kind::opening, "lost pending request");

    press(model, "[/B1\nh");
    check(model.current()->target == Target{Kind::instance, "B1"}, "lost grouped search result");
    model.key(left, 19);
    check(model.current()->target == Target{Kind::symbol, "Cell"}, "missing type group");
    check(model.branch(0) == Branch::closed, "unrelated group was opened");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        branches(duelFixture(argv[1]));
        instances();
    });
}
