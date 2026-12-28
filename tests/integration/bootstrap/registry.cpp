// Compare the contracts read by Strix with every registered library
// function. Reading a statement must never grant a route to output.
#include "compiler/compile.hpp"
#include "fixture.hpp"
#include "standard/library.hpp"

using namespace bootstrap;

static void operations(World& world) {
    for (const auto& [name, operation] : library::operations()) {
        const auto qualified = "^Strix" + name.substr(1);
        const auto equivalent = "? @" + name + " -> @Strix" + name.substr(1);
        check(read(world, equivalent) == Value{true}, name + " has two identities");

        const auto direct = read(world, "? ^" + name + "._ -> _");
        check(direct == read(world, "? " + qualified + "._ -> _"), name + " lost its qualified spelling");

        const auto& rows = std::get<Facts>(direct);
        const auto& inputs = operation.signature.parameters;
        check(rows.size() == inputs.size() + bool(operation.invoke), name + " has the wrong arity");
        Ordered keys;
        for (const auto& input : inputs) {
            keys.push_back(Atom{operation.signature.nodes[input.slot].text});
        }
        if (operation.invoke) keys.push_back(Atom{"->"});

        const auto fields = read(world, "Column (ContractOf @" + name + ") 2");
        check(fields == Value{keys}, name + " lost its parameter order");
    }
}

static void discovery(World& world) {
    check(read(world, "EntriesOf @S") == read(world, "EntriesOf @Strix"), "library roots disagree");
    const Reference module{"S.math", false, Layer::strix};
    const Reference maximum{"S.math.max", false, Layer::strix};
    const auto inverse = read(world, "? _.max -> @Strix.math.max");
    check(inverse == Value{Facts{{module, "max", maximum}}}, "inverse lookup lost the registered owner");

    const auto selected = read(world, "? ^Strix.math.max -> _");
    check(std::get<Reference>(std::get<Scalar>(selected)).selected, "contract became callable");

    world.bind("candidates", request("SettlementPolicies (Column (EntriesOf @Strix.math) 3)"));
    const Ordered expected{maximum, Reference{"S.math.min", false, Layer::strix},
                          Reference{"S.math.round", false, Layer::strix}};
    check(read(world, "candidates") == Value{expected}, "wrong functions selected from the module");
    check(read(world, "candidates.1 4 (-3)") == Value{4}, "could not call the discovered function");
}

static void authority(World& world) {
    world.bind("maximum", request("@Strix.math.max"));
    check(read(world, "maximum 7 2") == Value{7}, "captured library function failed");
    check(read(world, "maximum 3 8") == read(world, "S.math.max 3 8"), "changed library semantics");
    fails(world, "maximum 3", "InvalidArity");
    fails(world, "maximum true 3", "IncompatibleType");

    world.bind("emit", request("@S.print"));
    fails(world, "emit 7", "IncompatibleType");
    check(read(world, "? ^S.string.split._ -> _ ?count") == Value{3}, "lost ordered result");
    check(read(world, "? ^S.math.sum.numbers -> _") == Value{Ordered{Reference{"Integer", true}}},
          "lost ordered parameter");
}

static void classify(World& world) {
    const auto test = [&](const std::string& name, const std::string& role) {
        const auto expression = "Strata.PolicyRole true @" + name;
        check(read(world, expression) == Value{Atom{role}}, "incorrect policy classification for " + name);
    };
    test("S.math.max", "Result");
    test("S.math.abs", "Incompatible");
    test("S.collection.unique", "Incompatible");
    test("S.string.contains", "Incompatible");
    test("S.print", "Incompatible");
    test("Strata.PolicyRole", "Incompatible");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        World world(compile({}));
        loadReaders(world, argv[1]);
        operations(world);
        discovery(world);
        authority(world);
        classify(world);
    });
}
