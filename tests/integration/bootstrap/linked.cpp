// Compile and evaluate the policy classifier without opening a World or a session.
#include "compiler/declarations/collect.hpp"
#include "compiler/expressions/functions.hpp"
#include "check.hpp"
#include "interpreter/evaluation.hpp"

using namespace strix;

static Module declarations(const std::string& root) {
    auto source = readFiles({root + "/src/language/universe/policies.strix",
                             root + "/tests/integration/bootstrap/fields.strix"});
    auto examples = parse(R"(:: Numbers _
    first : ^Integer
    second : ^Integer
    third : ^Integer

:: Flags _
    first : ^Boolean
    second : ^Boolean

:: Unsafe -> ^Integer
    current : ^Integer
    proposal : ^Integer
    -> current / (proposal - proposal)

:: Decision -> ^Boolean
    first : ^Boolean
    second : ^Boolean
    -> first and second

:: ReadKeys -> + _
    -> Column (ContractOf @Strata.PolicyRole) 2

:: NativeCall -> ^Integer
    -> CallPair @Strix.math (PickKey) 7 4

:: PickKey -> ^Atom
    keys : KeysFor @S.math @S.math.min
    -> keys.1

:: AllSources -> + _
    -> ? _._ -> _
)", "linked.strix");

    source.insert(source.end(), examples.begin(), examples.end());
    return collect(std::move(source));
}

static void contracts(const Evaluation& view) {
    const auto role = [&](bool writes, const std::string& name) {
        return view.call("Strata.PolicyRole", {writes, Reference{name}});
    };
    check(role(true, "Unsafe") == Scalar{Atom{"Result"}}, "classification evaluated the function body");
    check(role(false, "Decision") == Scalar{Atom{"Result"}}, "lost the membership contract");
    check(role(true, "Decision") == Scalar{Atom{"Incompatible"}}, "accepted a membership policy for a change");
    check(role(true, "Numbers") == Scalar{Atom{"Incompatible"}}, "mistook three fields for a function");
    check(role(true, "Flags") == Scalar{Atom{"Incompatible"}}, "mistook two fields for a guard");

    const Ordered keys{Atom{"writes"}, Atom{"policy"}, Atom{"->"}};
    check(view.callValue("ReadKeys", {}) == Value{keys}, "the classifier's own contract was hidden");
    check(view.call("NativeCall", {}) == Scalar{4}, "could not discover and call a registered function");
}

static void requiresWorld(const Evaluation& view) {
    try {
        view.callValue("AllSources", {});
    } catch (const Failure& failure) {
        check(failure.diagnostic.type == "Indeterminate", "wrong diagnostic for an unavailable population");
        return;
    }
    throw std::runtime_error("answered a World-wide question without a World");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        auto code = declarations(argv[1]);
        const auto catalog = Catalog::link(code);
        linkFunctions(code.functions, catalog, code.symbols);

        const Evaluation view{code.functions, catalog, code.symbols};
        contracts(view);
        requiresWorld(view);
    });
}
