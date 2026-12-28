// A non-game document must work with the language alone, even when it defines
// names that the game profile assigns special meaning.
#include "compiler/declarations/collect.hpp"
#include "check.hpp"
#include "language/catalog.hpp"

using namespace strix;

static void sources() {
    auto specs = parse(R"(:: Action _
    Label : ^String
    Visible : ^Boolean
    Tag : ^Atom
    Next : ^Action
:: Schedule _
    Follows :
        ^Action : ^Action
)", "types");
    auto data = parse(R"(:: Morning ^Schedule
    Follows :
        @Wake : @Sleep
:: Wake ^Action
    Label : "Start \"work\""
    Visible : true
    Tag : Start
    Next : @Sleep
:: Sleep ^Action
    Label : "End"
    Visible : false
    Tag : Stop
    Next : @Wake
; daily ^Wake
    Visible : false
)", "data");
    data.insert(data.end(), specs.begin(), specs.end());

    const auto module = collect(data);
    const auto catalog = Catalog::compile(module.definitions);
    const auto& wake = catalog.definition("Wake");
    check(wake.at.location() == "data:4", "model source");
    check(wake.schema.at("Visible").at.location() == "types:3", "field source");
    check(get<std::string>(wake.values, "Label") == "Start \"work\"", "quoted value");
    check(get<Atom>(wake.values, "Tag").text == "Start", "atom");
    check(get<bool>(wake.values, "Visible"), "Boolean");
    check(get<Reference>(wake.values, "Next").name == "Sleep", "reference cycle");

    check(module.opening.size() == 1, "lost opening request");
    const auto daily = catalog.realize(module.opening.front());
    check(!get<bool>(daily, "Visible"), "lost instance override");
    check(get<bool>(catalog.boundValues("Wake"), "Visible"), "changed definition");
    rejects([&] { catalog.boundValues("Schedule"); }, "types:6: missing Follows on Schedule");

    const auto& edges = get<Table>(catalog.boundValues("Morning"), "Follows");
    check(std::get<Reference>(edges.at({"Wake"})).name == "Sleep", "reference pair");
}

static void bad(const std::string& source, const std::string& reason) {
    rejects([&] { Catalog::compile(collect(parse(source)).definitions); }, "test:" + reason);
}

static void discovery() {
    const auto module = collect(parse(R"(:: Schedule _
    Day : ^Day
    Label : ^String
:: Morning ^Schedule
    Day : @Monday
    Label : "@Mention"
:: Note _
    Body : ^String
:: Cycle _
    Next : ^Cycle
    Time : ^Time
:: A ^Cycle
    Next : @B
:: B ^Cycle
    Next : @A
)"));
    const auto& symbols = module.symbols;
    check(!symbols.find("Day")->defined(), "an unknown type became a concrete definition");
    check(!symbols.find("Monday")->defined(), "a reference became a definition");
    check(!symbols.find("Mention"), "a quoted value created a symbol");
    check(symbols.find("String")->universe == "Strix", "missing primitive");
    check(symbols.problem("A").find("^Time [undefined]") != std::string::npos, "broken cycle traversal");
    check(symbols.traces("Time").empty(), "invented a root for a cyclic reference");
    const auto paths = symbols.traces("Day");
    check(paths.size() == 1 && paths[0].size() == 2, "missing indirect reference");
    check(paths[0][0].owner == "Morning" && paths[0][1].site == "Day", "lost link ownership");

    const auto data = Catalog::link(module);
    check(data.knows("Note") && !data.knows("Schedule"), "dependency scope leaked");
    const auto table = collect(parse(":: Plan _\n    Items :\n        ^Key : ^Quantity"));
    check(table.symbols.find("Key")->users.front().site == "Items", "missed table key");
    check(table.symbols.find("Quantity")->users.front().at.line == 3, "missed table value");

    const auto other = collect(parse(":: Event _\n    Source : ^Signal\n:: Tick ^Signal\n"
                                     "    Next : @Tock\n:: Tock ^Signal\n"
                                     ":: Day ^Event\n    Source : @Tick"), {{"Signal", "Clock"}});
    const auto clock = Catalog::link(other);
    check(get<Reference>(clock.boundValues("Day"), "Source").name == "Tick", "custom universe reference");
    check(get<Reference>(clock.definition("Tick").values, "Next").name == "Tock", "external link lost");
    check(other.symbols.find("Tock")->users.front().owner == "Tick", "external reference not indexed");
    check(!other.symbols.find("Action"), "game vocabulary leaked into another universe");
}

static void diagnostics() {
    const auto raw = parse(":: Shape _\n    A : ^Atom\n    A : ^Integer");
    check(raw.at(0).bindings.size() == 2, "reader dropped repeated evidence");

    const auto first = parse(":: Shape _", "first");
    auto pair = parse(":: Shape _", "second");
    pair.insert(pair.begin(), first.begin(), first.end());
    rejects([&] { collect(pair); }, "second:1: duplicate definition Shape, first at first:1");

    bad(":: A ^B\n:: B ^A", "1: cyclic parent of A");
    bad(":: A ^B", "1: unknown parent ^B");
    bad(":: A _\n    Count : 5", "2: expected ^Type, got '5'");
    bad(":: A _\n    Count : ^Integ", "2: unknown type ^Integ");
    bad(":: A _\n    Count : ^Integer\n:: B ^A\n    Count : ^String", "4: cannot redefine field Count");
    bad(":: A _\n    Count : ^Integer\n:: B ^A\n    Count : 2147483648",
        "4: expected a 32-bit integer, got '2147483648'");
    bad(":: A _\n    Key : ^String\n:: B ^A\n    Key : Ada", "4: expected one quoted string");
    bad(":: A _\n    Key : ^String\n:: B ^A\n    Key : \"Ada\" bad", "4: expected one quoted string");
    bad(":: A _\n    On : ^Boolean\n:: B ^A\n    On : 1", "4: expected true or false");
    bad(":: A _\n    Key : ^A\n:: B ^A\n    Key : @Ghost", "4: unknown definition @Ghost");
    bad(":: A _\n    Key : ^A\n:: B ^A\n    Key : Ada", "4: expected a reference to ^A");
    bad(":: A _\n    Key : ^A\n:: B ^A\n    Key : @C\n:: C _", "4: @C does not satisfy ^A");
    bad(":: A _\n    Key : ^A\n    Key : ^A", "3: duplicate field Key");
    const auto mixed = parse("\t:: A _\n  Key : ^Integer\nLabel : ^String\n\t; a ^A\nLabel : \"a\"\n\tKey : 2");
    const auto module = collect(mixed);
    const auto values = Catalog::link(module).realize(module.opening.front());
    check(get<Number>(values, "Key") == 2, "leading whitespace changed a binding");
    check(parse("\t\r\n:: X _\r\n   \t\n").size() == 1, "blank lines and CRLF");

    const std::string table = ":: A _\n    T :\n        ^A : ^Integer\n:: B _\n:: C ^A\n    T :\n";
    bad(table + "        @B : 3", "7: @B does not satisfy ^A");
    bad(table + "        @C : true", "7: expected a 32-bit integer, got 'true'");
    bad(table + "        @C : 1\n        @C : 2", "8: duplicate key @C");
}

int main() {
    return verify([] {
        sources();
        discovery();
        diagnostics();
    });
}
