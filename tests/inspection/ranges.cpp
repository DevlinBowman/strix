// Exercise the same closed integer ranges in the inspector, opening bindings
// and generated instances without depending on any game-specific host.
#include "compiler/compile.hpp"
#include "terminal.hpp"

#include <set>

using namespace inspection_test;

static void sequences() {
    World world(compile(parse("")));
    auto model = browserFor(world);
    press(model, ":1 .. 10 >> _ % 2 == 0\n");
    includes(model.overlay.text, "[5] 2 4 6 8 10");

    const auto numbers = [&](const std::string& line) {
        return std::get<NumberList>(world.answer(request(line)));
    };
    check(numbers("-2..2") == NumberList{-2, -1, 0, 1, 2}, "signed range");
    check(numbers("4 .. 1") == NumberList{4, 3, 2, 1}, "descending range");
    check(numbers("6 .. 1 step -2") == NumberList{6, 4, 2}, "negative step");
    check(numbers("1 .. 6 step 2") == NumberList{1, 3, 5}, "positive step");
    check(numbers("2147483647 .. 2147483647") == NumberList{2147483647}, "integer limit");
    check(numbers("1 .. 4 >> _ < 0").empty(), "empty filter");

    rejects([&] { numbers("1 .. 3 step 0"); }, "<input>: range step cannot be zero");
    rejects([&] { numbers("3 .. 1 step 1"); }, "<input>: range step points away from the endpoint");
    rejects([&] { numbers("-2147483648 .. 2147483647"); }, "<input>: range exceeds 100000 values");
}

static void openings() {
    World world(compile(parse(R"(evens : 1 .. 10 >> _ % 2 == 0

:: Cell _
    X : ^Integer
    Y : ^Integer

; _ ^Cell
    X : 1 .. 5
    Y : 1 .. 6
)")));
    const auto value = world.answer(request("evens >> _ > 4"));
    check(std::get<NumberList>(value) == NumberList{6, 8, 10}, "filtering a named range");
    const auto count = world.answer(request("evens ?count"));
    check(std::get<Number>(std::get<Scalar>(count)) == 5, "changed original binding");

    std::set<std::pair<Number, Number>> points;
    for (const auto& id : world.find("Cell")) {
        const auto& fields = world.instance(id).fields;
        const auto x = get<Number>(fields, "X");
        const auto y = get<Number>(fields, "Y");
        check(x >= 1 && x <= 5 && y >= 1 && y <= 6, "outside grid");
        check(points.emplace(x, y).second, "duplicate coordinates");
    }
    check(points.size() == 30, "incomplete Cartesian product");

    world.extend(parse(R"(; Upper{X} ^Cell
    X : 1 .. 2
    Y : 7
)"));
    check(world.find("Cell").size() == 32, "repeated earlier opening");
    const auto columns = world.answer(request("@Upper2.X..4"));
    check(std::get<NumberList>(columns) == NumberList{2, 3, 4}, "compact path endpoint");

    rejects([&] { world.extend(parse("; {X:A} ^Cell\n X : 1 .. 2\n Y : 1 .. 2")); },
            "test:1: duplicate generated identity A");
    rejects([&] { world.extend(parse("; _ ^Cell\n X : 1 .. 400\n Y : 1 .. 400")); },
            "test:3: opening exceeds 100000 instances");
    check(world.find("Cell").size() == 32, "partial opening after failed expansion");
}

int main() {
    return verify([] {
        sequences();
        openings();
    });
}
