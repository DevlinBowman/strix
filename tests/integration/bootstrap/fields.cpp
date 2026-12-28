// Inspect actual values and use the resulting rows as inputs to Strix
// functions. The readers operate independently of the selected World vocabulary.
#include "compiler/compile.hpp"
#include "fixture.hpp"
#include "language/sequences/combine.hpp"

using namespace bootstrap;

static World records(const std::string& root) {
    World world(compile(parse(R"(:: Record _
    id : ^Integer
    Count : ^Integer
    Enabled : ^Boolean
    Label : ^String
    Position : ^Atom
    + Numbers : ^Integer

; sample ^Record
    id : 42
    Count : 0
    Enabled : false
    Label : "one"
    Position : First
    + Numbers :
        3
        5

:: Increase ^Action
    target : ^Record
    change : Count = (ReadCount target) + 1

:: ReadCount -> ^Integer
    ; item : ^Record
    -> ? @item.Count -> _

:: FirstPosition -> ^Boolean
    ; item : ^Record
    -> ? @item.Position -> First

:: SameCount ^Filter
    is : ^Record
    where : ? @sample.Count -> Count

:: Details -> + _
    ; item : ^Record
    field : item.Count
    -> +(field ?owner | field ?key | field ?type | field ?value)
)")));
    loadReaders(world, root);
    return world;
}

static void fields(World& world) {
    const InstanceId sample{"sample"};
    const auto keys = [&](const std::string& literal, const std::string& key) {
        const auto result = read(world, "KeysFor @sample " + literal);
        check(result == Value{Ordered{Atom{key}}}, "lost the type or key of " + literal);
    };
    keys("0", "Count");
    keys("false", "Enabled");
    keys("\"one\"", "Label");
    check(world.callValue("KeysFor", {sample, Atom{"First"}}) == Value{Ordered{Atom{"Position"}}}, "lost Atom");
    check(read(world, "FirstPosition @sample") == read(world, "? @sample.Position -> First"), "lost literal Atom");
    check(world.matches("SameCount", sample), "an implicit subject field was interpreted as an Atom");
    check(read(world, "? @sample._ -> 0") == Value{Facts{{sample, "Count", Number{0}}}}, "zero matched false");
    check(read(world, "? @sample.Numbers -> _") == Value{Ordered{3, 5}}, "lost ordered values");

    check(read(world, "sample.id") == Value{42}, "id field was treated as metadata");
    check(read(world, "sample ?id") == Value{sample}, "identity was treated as a field");
    const auto details = read(world, "Details @sample");
    check(details == Value{Ordered{sample, Atom{"Count"}, Reference{"Integer", true}, 0}}, "wrong field details");
    check(std::get<Reference>(std::get<Ordered>(details)[2]).selected, "type became a callable identity");

    world.bind("live", request("sample.Count"));
    world.bind("snapshot", request("@live"));
    world.bind("zero", request("? @sample._ -> 0"));
    world.bind("previous", request("@zero"));
    check(read(world, "+(live ?owner | live ?key)") == Value{Ordered{sample, Atom{"Count"}}}, "lost the alias");
    fails(world, "+(snapshot ?owner)", "InvalidAddress");

    const auto trace = world.observe("ReadCount", {sample});
    const auto& body = world.rules().functions.at("ReadCount");
    check(trace.reads.size() == 1 && trace.reads.front().field == "Count", "relationship read missing or duplicated");
    const auto& observed = trace.reads.front();
    check(observed.at.line == body.nodes[body.result].at.line, "lost the authored read site");
    check(observed.subject == Scalar{sample} && observed.value == Scalar{0}, "wrong relationship observation");

    const auto change = world.apply("Increase", sample);
    const auto& reads = change.single().reads;
    check(reads.size() == 1 && reads.front().field == "Count", "nested read did not reach its caller");
    check(read(world, "live") == Value{1} && read(world, "snapshot") == Value{0}, "lost capture timing");
    check(read(world, "#zero") == Value{0} && read(world, "#previous") == Value{1}, "lost live question");
}

static void contracts(World& world) {
    check(read(world, "? ^Record.Numbers -> _") == Value{Ordered{Reference{"Integer", true}}}, "lost element type");
    const auto signature = read(world, "ContractOf @Column");
    const auto rows = std::get<Ordered>(signature);
    check(rows.size() == 3, "wrong contract size");
    const auto last = std::get<Ordered>(sequence::unpack(rows.back()));
    check(last[1] == Scalar{Atom{"->"}} && sequence::unpack(last[2]) == Value{Ordered{Atom{"_"}}},
          "lost open ordered result");

    check(read(world, "SelectorSlots @Action") == Value{Ordered{Atom{"target"}}}, "missing Action role");
    check(read(world, "RoleSlots @Action (? ^Filter.is -> _)") == Value{Ordered{Atom{"target"}}},
          "a contract could not consume the result of another");
    check(read(world, "SubjectsOf @Increase") == Value{Ordered{Reference{"Record", true}}}, "wrong selector");
    check(read(world, "SettleProposal @Increase 7 8") == Value{8}, "invented a settlement policy");
    fails(world, "RoleSlots @Action (? ^Unknown.is -> _)", "Undefined");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        auto world = records(argv[1]);
        fields(world);
        contracts(world);
    });
}
