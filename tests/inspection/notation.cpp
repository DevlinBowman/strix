// Guard the documented symbol inventory and the distinctions that disappear if a glyph has just one gloss.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/description/description.hpp"

using namespace inspection_test;

static void inventory(const World& world) {
    std::istringstream marks(R"marks(
        :: : ; ^ @ . .^ ^. .- .% _ -> <- <-> ? # + - % $ | >> * / .. = == != < <= > >=
        ( ) () +() +( @( { } {} {{ }} :A // " ' \ S ^Strix and or not if then else step true false
        ?id ?type ?concept ?count ?lowest ?has ?exists ?value ?owner ?key ?random
        ^Integer ^Atom ^String ^Boolean ^Selector ^Predicate ^Mutation
    )marks");
    std::string mark;
    while (marks >> mark) {
        const auto reading = inspection::describe(world, mark);
        check(reading.find(mark + "\n    ") == 0, "missing contexts for " + mark);
    }

    std::set<std::string> names;
    for (const auto& item : inspection::readingDefinitions()) {
        check(names.insert(item.name).second, "duplicate reading " + item.name);
        check(inspection::nativeDeclaration("Strix." + item.name) == &item, "hidden reading " + item.name);
    }
}

static void contexts(const World& world) {
    const auto examples = [&](const std::string& mark, std::initializer_list<std::string> snippets) {
        const auto text = inspection::describe(world, mark);
        for (const auto& snippet : snippets) includes(text, snippet);
    };

    examples(";", {"; North ^Player", "; subject : ^Alive", "; North Life", "; _ ^Player"});
    examples("+", {"2 + 3", "first + last", "hits + extras", "items + 3", "+(a | b)", "+ items : ^Integer",
                   "change : Life + 5", "+ Hits : 3 | 2 | 1", "-> + _"});
    examples("->", {"Owner -> ^Player", "@card.Owner -> @North", "Total -> ^Integer", "-> player.Life", "-> 5"});
    examples("^", {":: Player ^Character", "Life : ^Integer", "not ^Alive", "@North_1.^.Life", "Vitality : ^Alive"});
    examples("#", {"#items", "#text", "#@South.Hits", "#^Player", "#(1 .. 6)", "source line"});
    examples("*", {"a * b", "* Life : 5"});
    examples("%", {"a % b", "% Review : 2", "? %Balance", "@Scout.%Review"});
    examples("-", {"a - b", "-x", "-3", "items.-1", "change : Life - 5", "@Player.Life.-Reason"});
    examples("?", {"? ^Alive", "? Heal", "? @card.Owner -> _", "? _._ -> _", "?count", "?lowest", "?random"});
    examples("_", {":: Character _", "; _ ^Player", "-> _", "_.Life", "_._ -> _", "S.print _"});
}

static void requests(const World& world) {
    const auto ask = [&](const std::string& line) { return inspection::describe(world, line); };
    includes(ask("? ^Alive and _.Life < _.FullLife"), "the subject belongs to Alive and (the subject's Life");
    includes(ask("? @Bea.Life < 10"), "Test whether the Life of @Bea is less than 10");
    includes(ask("? Heal"), "eligible targets of Heal");
    includes(ask("? %Balance"), "the address has the tag Balance");
    includes(ask("? ^Player and %Review"), "the subject belongs to Player and the subject has the tag Review");
    includes(ask("@Filter"), "With a clause named where serving as the Predicate.");
    includes(ask("? ^Player and %Review"), "including tags on their declared ancestors");
    includes(ask("? _.Life % 2 == 0"), "remainder");
    includes(ask("#^Player"), "count of the individuals belonging to Player");
    includes(ask("1 .. 6 step 2 >> _ > 1 ?count"), "count of the entries in the integers from 1 through 6 in steps of 2");
    includes(ask("@(team ?lowest Life)"), "captured value of the first member of team with the lowest Life");
    includes(ask("team ?random"), "one random entry from team");
    includes(ask("Bea ?has Life"), "Bea has a field named Life");

    includes(ask("? @card.Owner -> @Ada"), "Does the Owner of @card point to @Ada?");
    includes(ask("? @card.Owner -> _"), "Which individuals does the Owner of @card point to?");
    includes(ask("? _.Owner -> @Ada"), "Which individuals point through Owner to @Ada?");
    includes(ask("? _.Owner -> _"), "Which sources and destinations are connected by Owner?");
    includes(ask("? @card._ -> @Ada"), "Which relationships point from @card to @Ada?");
    includes(ask("? @card._ -> _"), "Which relationships and destinations follow from @card?");
    includes(ask("? _._ -> @Ada"), "Which sources and relationships point to @Ada?");
    includes(ask("? _._ -> _"), "Which sources, relationships and destinations are connected?");
    includes(ask("? ^Card.Owner -> _"), "Which destination type does ^Card.Owner require?");
    includes(ask("? @Ada.Neighbor <-> @Bea"), "Require the reverse link");
    check(ask("@Ada <- @card.Owner") == ask("@card.Owner -> @Ada"), "changed direction of reverse link");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        const World world(compile(duelFixture(argv[1])));
        inventory(world);
        contexts(world);
        requests(world);
    });
}
