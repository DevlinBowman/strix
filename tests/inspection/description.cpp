// Verify that authored structure controls the reading, even after the live World changes.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/description/description.hpp"
#include "language/universe/universe.hpp"

using namespace inspection_test;

static void functions(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/annotations/positions.strix"})));
    const auto ask = [&](const std::string& line) { return command(world, {}, ":describe " + line).text; };

    const auto total = ask("@Total");
    check(total == R"(Define a function named Total with a return type of Integer.
    With a parameter named items, which must be an ordered collection of values of type Integer.
    Return the following result.
        If the number of entries in items is equal to 0,
        then return 0.
        Otherwise, return the last entry in items plus the result of calling Total with the entries in items from the first position through the second-to-last position.
)", total);

    includes(ask("-> items.-1"), "Return the last entry in items.");
    includes(ask("if : #items == 0"), "If the number of entries in items is equal to 0,");
    includes(ask("then : 0"), "then use 0.");
    includes(ask("else : items.-1"), "Otherwise, use the last entry in items.");
    includes(ask("#@arrival"), "number of Unicode code points in @arrival");
    includes(ask("@Last"), "whose type is left open");
    includes(ask(":: Total -> ^Integer"), "return type of Integer");
    includes(ask("#items == 0"), "Test whether the number of entries in items is equal to 0.");
    includes(ask("items.-1 + Total items.(1 .. -2)"), "calling Total with the entries in items");
    includes(ask("hits + hits"), "followed by the entries of hits");
    includes(ask("hits + 1"), "with 1 appended as one entry");
    includes(ask("\"a\" + \"b\""), "\"a\" followed by \"b\"");
    includes(ask("#\"abc\""), "Unicode code points");
    includes(ask("2 + 3 * 4"), "2 plus (3 multiplied by 4)");
    includes(ask("1 / 0"), "divided by 0");
    includes(ask("$text.'does-not-exist'"), "captured from $text.'does-not-exist'");
    includes(ask("S.print 5"), "S.print 5");

    auto browser = browserFor(world);
    press(browser, "::describe @Total\n");
    includes(browser.overlay.text, total);
}

static void rules(const std::string& root) {
    World world(compile(duelFixture(root)));
    const auto ask = [&](const std::string& line) { return command(world, {}, ":describe " + line).text; };

    includes(ask(":: Character _"), "Define Character with no parent.");
    includes(ask("@Player.Life"), "With a property named Life, which must be of type Integer.");
    excludes(ask("@Player.Life"), "FullLife");
    includes(ask("Life : ^Integer"), "Life must be of type Integer.");
    includes(ask("@RemainingLife"), "must be a live individual belonging to Alive");
    includes(ask("@Wounded"), "Where the subject's Life is less than the subject's FullLife.");
    includes(ask("@Vitality"), "Select Dead when the subject's Life is less than 0.");
    includes(ask("@Hit"), "must belong to Alive or Critical");
    includes(ask("@Hit.change"), "decreasing Life by 5");
    includes(ask("@Heal"), "increasing Life by 5");
    check(ask("Heal") == ask("@Heal"), "lost a known action");
    check(ask("Wounded") == ask("@Wounded"), "lost a bare filter");
    check(ask("RemainingLife") == ask("@RemainingLife"), "treated a function name as a call");
    check(ask("Player") == ask("@Player"), "lost a bare definition");
    check(ask("Ada") == ask("@Ada"), "lost a bare instance");
    includes(ask("Ada.Life"), "Player.Life");
    includes(ask("Bea.Vitality"), "Select Alive");
    includes(ask("@Revive"), "setting Life to 1");
    includes(ask("@Heal Bea"), "Check whether Bea qualifies for Heal.");
    includes(ask("; Ada ^Player"), "Create an instance named Ada of type Player.");

    const auto before = command(world, {}, ":state").text;
    includes(ask("team : ^Alive"), "Bind team to the current members of Alive.");
    includes(ask("Heal Bea"), "Attempt to apply Heal to Bea.");
    includes(ask("^Player >> Hit"), "apply Hit to the current entry");
    includes(ask("saved : @Bea.Life"), "Bind saved to the current value of Bea.Life");
    check(command(world, {}, ":state").text == before, "description changed state");
    check(!world.bindings().count("saved"), "description captured a binding");

    world.apply("Heal", {"Bea"});
    includes(ask("; Bea"), "Life initially set to 5");
    includes(ask("; Bea Life"), "Read Life on the live instance Bea");
    includes(ask("@Bea.^.Life"), "the Life of the declared parent of @Bea");
}

static void names() {
    World world(compile(parse(R"(:: Player _
    Name : ^String
:: OwnedItem _
    ; Owner : ^Player
        - Meaning : "The player who supplied the card."
    HP : ^Integer
:: Card ^OwnedItem
    HP : 4
    Name : ^String
; Ada ^Player
    Name : "Ada"
; c3 ^Card
    Name : "Scout"
    Owner -> @Ada
:: HealOnce ^Action
    target : ^Card
    change : HP + 1
)")));
    const auto ask = [&](const std::string& name) {
        return command(world, {}, ":describe " + name).text;
    };

    const auto owner = ask("Owner");
    includes(owner, "OwnedItem.Owner");
    includes(owner, "live instance of type Player");
    includes(owner, "The player who supplied the card.");
    excludes(owner, "HP");
    check(ask("Card.Owner") == owner, "ignored inherited property");
    check(ask("@c3.Owner") == owner, "missed the holder's definition");
    includes(ask("c3.Owner.Name"), "Player.Name");
    includes(ask("Card.HP"), "type Integer");
    includes(ask("Card.HP"), "defaulting to 4");
    includes(ask("Name"), ":describe Player.Name");
    includes(ask("Name"), ":describe Card.Name");
    includes(ask("card.owner"), "case-sensitive");
    includes(ask("@card.owner"), ":describe @Card.Owner");
    includes(ask("Heal"), "No declaration or binding named Heal");
    includes(ask("Heal"), ":describe HealOnce");
    excludes(ask("Heal"), "Define HealOnce");
    rejects([&] { command(world, {}, "describe Heal"); }, "To inspect Heal, use :describe Heal");
    includes(ask("missing"), ":help world");

    command(world, {}, "card : c3");
    check(ask("card.Owner") == owner, "lost an alias of an individual");
    includes(ask("@card.owner"), ":describe @card.Owner");
    int count = 0;
    world.bind("lazy", [&](const World&) -> Value {
        ++count;
        return Scalar{InstanceId{"c3"}};
    });
    includes(ask("lazy.Owner"), "live calculation");
    check(count == 0, "description evaluated a live binding");
}

static void vocabulary(const std::string& root) {
    World world(compile(duelFixture(root)));
    const auto ask = [&](const std::string& line) { return command(world, {}, line).text; };
    includes(ask("@Strix.Equality.-Reading"), "{} is equal to {}");
    includes(ask("@Filter.where.-Reading"), "Where {}.");
    includes(ask("? %Arithmetic"), "@Strix.Addition");
    check(!world.rules().symbols.find("Equality"), "reading introduced a World symbol");

    const auto universe = std::make_shared<strata::Universe>(parse(R"(:: Check _
    - Reading : "Define {} as a check."
    from : ^Selector
        - Reading : "Consider {}."
    when : ^Predicate
        - Reading : "Keep the subject if {}."
)"));
    World custom(compile(parse(R"(:: Character _
    Life : ^Integer
:: Positive ^Check
    - Reading : "World note"
    from : ^Character
    when : Life > 0
        - Reading : "Ordinary note"
)"), universe));

    const auto text = inspection::describe(custom, "@Positive");
    includes(text, "Define Positive as a check.");
    includes(text, "Consider Character.");
    includes(text, "Keep the subject if the subject's Life is greater than 0.");
    includes(text, "metadata named Reading containing \"Ordinary note\"");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        functions(argv[1]);
        rules(argv[1]);
        names();
        vocabulary(argv[1]);
    });
}
