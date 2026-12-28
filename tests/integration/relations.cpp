// Ask the same question from each end of a link and after naming its answer.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "runtime/world.hpp"

#include <algorithm>

using namespace strix;

static bool contains(const Facts& facts, const Fact& fact) {
    return std::find(facts.begin(), facts.end(), fact) != facts.end();
}

static void incomplete() {
    World world(compile(parse(":: Rule _")));
    world.bind("live", request("? _.Uses -> @Rule"));
    world.bind("empty", request("@live"));
    world.bind("present", request("? #@live > 0"));
    check(world.answer(request("live")) == Value{InstanceList{}}, "invented a source");
    check(world.answer(request("present")) == Value{false}, "empty answer counted as present");

    world.extend(parse(":: Bound _\n    Uses : @Rule"));
    const Facts expected{{Reference{"Bound"}, "Uses", Reference{"Rule"}}};
    check(world.answer(request("live")) == Value{expected}, "empty answer fixed the wrong result type");
    check(world.answer(request("empty")) == Value{InstanceList{}}, "captured empty answer changed");
    check(world.answer(request("present")) == Value{true}, "first answer fixed the predicate's input type");
}

static void pending() {
    World world(compile(parse(R"(:: Rule _
:: Known _
    Uses : @Rule
    Other : @Missing
)")));
    for (const auto* query : {"? @Known.Uses -> @Rule", "? _.Uses -> @Rule"}) {
        rejects([&] { world.answer(request(query)); }, "Known.Other -> @Missing [undefined]");
    }
    const auto unrelated = world.answer(request("? _.Unrelated -> @Rule"));
    check(unrelated == Value{InstanceList{}}, "unrelated pending declaration hid an answer");

    world.extend(parse(":: Missing _"));
    const auto rows = std::get<Facts>(world.answer(request("? _.Uses -> @Rule")));
    check(contains(rows, {Reference{"Known"}, "Uses", Reference{"Rule"}}), "lost the resolved definition");
}

static void decisions() {
    World world(compile(parse(R"(:: Item _
    N : ^Integer
:: Sign ^Filter
    is : ^Item
    Positive : N > 0
    Other : else
:: Above ^Filter
    is : ^Item
    where : N > 0
    else : Below
:: Nonnegative ^Invariant
    is : ^Item
    where : N >= 0
; x ^Item
    N : 0
)")));

    const auto reverse = std::get<Facts>(world.answer(request("? _.is -> @x")));
    check(reverse.size() == 2, "inverse selection included a guarantee or lost an outcome");
    for (const auto* name : {"Other", "Below"}) {
        check(contains(reverse, {Reference{name}, "is", InstanceId{"x"}}), "lost a fallback outcome");
        const auto query = "? @" + std::string(name) + ".is -> @x";
        check(world.answer(request(query)) == Value{true}, "direct decision disagreed with inverse");
    }

    const auto links = std::get<Facts>(world.answer(request("? @x._ -> ^Other")));
    check(contains(links, {InstanceId{"x"}, "Sign", Reference{"Other", true}}), "lost a derived relationship");
    check(world.answer(request("? @Nonnegative.is -> _")) == Value{InstanceList{}}, "a guarantee granted membership");
    check(world.answer(request("? @Sign.is -> _")) == Value{InstanceList{}}, "a peer group granted membership");
}

// An unrelated subject with an invalid predicate cannot decide whether
// the supplied individual qualifies. An open question still inspects both.
static void closedSelection() {
    World world(compile(parse(R"(:: Item _
    Count : ^Integer
; enough ^Item
    Count : 2
; broken ^Item
    Count : 0
:: Valid ^Filter
    is : ^Item
    where : 4 / Count >= 1
)")));

    check(world.answer(request("? @Valid.is -> @enough")) == Value{true}, "lost requested subject");
    try {
        world.answer(request("? @Valid.is -> _"));
    } catch (const Failure& error) {
        check(error.diagnostic.type == "DivisionByZero", "wrong failure from open selection");
        return;
    }
    check(false, "open selection skipped a broken subject");
}

static void liveRows(const std::string& root) {
    World world(compile(duelFixture(root)));
    world.bind("current", request("? _.target -> _"));
    world.bind("opening", request("@current"));

    const auto read = [&](const std::string& name) {
        return std::get<Facts>(world.answer(request(name)));
    };
    const auto initial = read("opening");
    const Fact eligible{Reference{"Heal"}, "target", InstanceId{"Ada"}};
    check(!contains(initial, eligible), "Ada starts at full Life");

    world.preview("Hit", {"Ada"});
    check(read("current") == initial, "preview changed the live answer");

    world.apply("Hit", {"Ada"});
    check(contains(read("current"), eligible), "live query did not acquire Ada");
    check(read("opening") == initial, "captured rows changed");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        incomplete();
        pending();
        decisions();
        closedSelection();
        liveRows(argv[1]);
    });
}
