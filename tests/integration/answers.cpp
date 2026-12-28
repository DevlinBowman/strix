// Check live and captured rows, including demand and short circuiting of predicates.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "runtime/world.hpp"

using namespace strix;

static void rows(const std::string& root) {
    World world(compile(duelFixture(root)));
    world.bind("links", request("? _.target -> _"));
    world.bind("start", request("@links"));
    world.bind("more", request("? #@links > #@start"));
    world.bind("saved", request("links ?count"));
    world.bind("life", request("Ada.Life"));
    world.bind("original", request("@life"));
    world.bind("hurt", request("? @life < @original"));

    const auto initial = world.answer(request("saved"));
    check(world.answer(request("? _.target -> _ ?count")) == initial, "lost rows in a binding");
    check(world.answer(request("#links")) == initial, "length disagreed with the count");
    check(world.answer(request("more")) == Value{false}, "invented an increase");

    world.apply("Hit", {"Ada"});
    check(world.answer(request("more")) == Value{true}, "predicate did not see new rows");
    check(world.answer(request("hurt")) == Value{true}, "live field input was frozen");
    check(world.answer(request("saved")) == initial, "stored count was recomputed");
    check(world.answer(request("start ?count")) == initial, "captured rows changed");
}

static void demand(const std::string& root) {
    World world(compile(duelFixture(root)));
    int calls = 0;
    world.bind("allowed", [&](const World&) {
        ++calls;
        return Value{true};
    });
    world.bind("selected", request("^Player >> @allowed"));
    world.bind("skipped", request("? false and #@selected > 0"));
    world.bind("needed", request("? #@selected > 0 and #@selected == 2"));

    check(world.answer(request("skipped")) == Value{false}, "the skipped branch changed the answer");
    check(calls == 0, "linking a predicate forced an unused population");
    check(world.answer(request("needed")) == Value{true} && calls == 1, "repeated a read for each use or player");
    check(world.answer(request("needed")) == Value{true} && calls == 2, "cached a read across evaluations");

    world.bind("low", request("^Critical ?lowest Life"));
    world.bind("critical", request("^Critical"));
    world.bind("zero", request("? #@critical > 0 and @low.Life == 0"));
    check(world.answer(request("zero")) == Value{false}, "forced a choice from an empty population");
    world.apply("Hit", {"Bea"});
    check(world.answer(request("zero")) == Value{true}, "failed to demand a now-available choice");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing fixture root");
        rows(argv[1]);
        demand(argv[1]);
    });
}
