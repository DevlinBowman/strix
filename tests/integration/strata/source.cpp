// Change only the authored universe. These cases catch native fallback,
// hardcoded binding names and disagreement between preview and execution.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "language/universe/universe.hpp"

#include <fstream>

using namespace strix;

static std::string replace(std::string text, const std::string& old, const std::string& replacement) {
    const auto pos = text.find(old);
    check(pos != std::string::npos, "missing original text " + old);
    text.replace(pos, old.size(), replacement);
    return text;
}

static UniverseSource source(const std::string& code) {
    return std::make_shared<strata::Universe>(parse(code, "rules"));
}

static void behavior(const std::string& code, const Document& game) {
    World native(compile(game));
    std::istringstream input(code);
    std::ostringstream flat;
    std::string line;
    while (std::getline(input, line)) {
        line.erase(0, line.find_first_not_of(" \t"));
        flat << line << '\n';
    }

    World unindented(compile(game, source(flat.str())));
    check(unindented.find("Wounded") == native.find("Wounded"), "whitespace changed the universe");
    check(unindented.preview("Hit", {"Ada"}).change.single().after == Scalar{5}, "whitespace changed action");

    World altered(compile(game, source(replace(code, "-> proposed", "-> proposed - 5"))));
    check(native.preview("Hit", {"Ada"}).change.single().after == Scalar{5}, "altered native semantics");
    check(altered.preview("Hit", {"Ada"}).change.single().after == Scalar{0}, "ignored authored change");
    altered.apply("Hit", {"Ada"});
    check(get<Number>(altered.instance({"Ada"}).fields, "Life") == 0, "ignored authored result");
    altered.extend(parse(":: SetLife ^Action\ntarget : ^Player\nchange : Life = 7"));
    check(altered.preview("SetLife", {"Ada"}).change.single().after == Scalar{2}, "assignment skipped proposal policy");
    altered.apply("SetLife", {"Ada"});
    check(get<Number>(altered.instance({"Ada"}).fields, "Life") == 2, "assignment skipped checked write");

    World stricter(compile(game, source(replace(code, "is and where", "is and where and false"))));
    const auto location = stricter.rules().declaration("Alive").at.location();
    rejects([&] { stricter.find("Wounded"); }, location + ": gap for ; Ada");
    rejects([&] { stricter.apply("Heal", {"Bea"}); }, location + ": gap for ; Bea");

    World permissive(compile(game, source(replace(code, "is and where", "where"))));
    permissive.apply("Hit", {"Bea"});
    check(permissive.find("Wounded").empty(), "a policy admitted a subject outside its source");
    rejects([&] { permissive.apply("Heal", {"Bea"}); }, "Bea not Wounded <- not Alive");

    World unchecked(compile(game, source(replace(code, "-> target", "-> true"))));
    rejects([&] { unchecked.apply("Heal", {"Ada"}); }, "Ada not Wounded");
    check(unchecked.find("Heal") == std::vector<InstanceId>{{"Bea"}}, "guard bypassed the target");

    World denied(compile(game, source(replace(code, "-> target", "-> false"))));
    rejects([&] { denied.preview("Hit", {"Ada"}); }, "Hit rejected for Ada");
    rejects([&] { denied.apply("Hit", {"Ada"}); }, "Hit rejected for Ada");
    check(get<Number>(denied.instance({"Ada"}).fields, "Life") == 10, "rejected action wrote state");
}

static void vocabulary(std::string code) {
    code = replace(code, "is : ^Selector", "from : ^Selector");
    code = replace(code, "where : ^Predicate", "test : ^Predicate");
    code = replace(code, "target : ^Selector", "subject : ^Selector");
    code = replace(code, "change : ^Mutation", "effect : ^Mutation");
    code = replace(code, "@Filter.Matches", "@Eligible");
    code = replace(code, ":: Filter.Matches", ":: Eligible");
    code = replace(code, "@Action.Decide", "@Permit");
    code = replace(code, ":: Action.Decide", ":: Permit");
    code = replace(code, "@Action.Change", "@Next");
    code = replace(code, ":: Action.Change", ":: Next");

    const auto game = parse(R"(:: Box _
Count : ^Integer
:: Full ^Filter
from : ^Box
test : Count > 0
:: Take ^Action
subject : ^Full
effect : Count - 1
:: Base -> _
operation : ^Action
-> operation.subject.from
; box ^Box
Count : 1
)");
    const auto universe = source(code);
    World world(compile(game, universe));
    check(std::get<Reference>(world.call("Base", {Reference{"Take"}})).name == "Box",
          "field traversal lost the renamed selector links");
    std::ostringstream out;
    inspect(out, world.rules(), "Box");
    inspect(out, world.rules(), "Action");
    inspect(out, world.rules(), "Filter");
    preview(out, world, "Take", {"box"});
    check(out.str().find(":: Eligible ->") != std::string::npos, "filter function hidden");
    check(out.str().find(":: Permit ->") != std::string::npos, "admission function hidden");
    check(out.str().find(":: Next ->") != std::string::npos, "proposal function hidden");
    check(out.str().find("Full.test") != std::string::npos, "wrong predicate use");
    check(out.str().find("Take.effect") != std::string::npos, "wrong mutation use");
    check(out.str().find("subject : ^Full") != std::string::npos, "wrong preview relation");
    world.apply("Take", {"box"});
    check(world.find("Full").empty(), "renamed roles were ignored");
    rejects([&] { compile(game); }, "test:3: missing is on Full");
}

static void invalid(const std::string& code) {
    rejects([&] { source(replace(code, "where : ^Predicate", "where : ^Selector")); },
            "rules:4: ambiguous bindings is and where");
    rejects([&] { source(replace(code, "@Action.Change", "@Adjust")); },
            "Action.propose -> @Adjust [undefined]");
    rejects([&] { source(replace(code, "target : ^Boolean", "target : ^Integer")); },
            "Action.decide -> @Action.Decide expected ^Boolean for target, got ^Integer at rules:21");
    rejects([&] { source(replace(code, "is and where", "Missing is where")); },
            "Filter.matches -> @Filter.Matches -> Missing [undefined]");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        const std::string root = argv[1];
        std::ifstream input(root + "/tests/integration/strata/policies.strix");
        check(input.good(), "missing universe");
        std::ostringstream code;
        code << input.rdbuf();

        behavior(code.str(), duelFixture(root));
        vocabulary(code.str());
        invalid(code.str());
    });
}
