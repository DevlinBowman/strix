// Verify that the host supplies inert scalar data once and that inspection can round-trip it.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/annotations.hpp"

#include <filesystem>

using namespace inspection_test;

static void providers() {
    int calls = 0;
    const std::string payload = "a \"quoted\" | value\n:: Fake _\n$missing.key\\n\t\033";
    Providers sources;
    sources["test"] = [&](const std::string& key, const Source&) -> ExternalValue {
        ++calls;
        if (key == "number") return 7;
        if (key == "flag") return true;
        return payload;
    };

    std::istringstream source(R"(saved : $test.message
extended : $test.message + "!"
parts : +($test.number|$test.message)
:: Card _
    Text : ^String
    Cost : ^Integer
    Enabled : ^Boolean
; card ^Card
    Text : $test.message
    Cost : $test.number
    Enabled : $test.flag
    - Message : $test.message

:: Price -> ^Integer
    -> $test.number + 2
)");
    auto document = read(source, "sample", sources);
    World world(compile(document));
    check(calls == 3, "captured the same key twice");
    check(world.call("Price", {}) == Scalar{9}, "external expression input");
    check(world.resolve("extended").contents("extended") == Value{Scalar{payload + "!"}}, "capture concatenation");
    check(world.resolve("parts").contents("parts") == Value{Ordered{7, payload}}, "capture in constructor");
    check(get<bool>(world.instance({"card"}).fields, "Enabled"), "flag lost its type");
    check(!world.rules().symbols.find("Fake"), "text became source");
    check(world.resolve("saved").contents("saved") == Value{Scalar{payload}}, "top-level capture");
    check(inspection::annotation(world, "card.-Message") == Value{Scalar{payload}}, "annotation capture");

    world.extend(parse(":: Other _"));
    const auto state = command(world, {}, ":state").text;
    excludes(state, "\033");
    auto restored = parse(state);
    restored.insert(restored.begin(), document.at(1));
    World copy(compile(restored));
    check(get<std::string>(copy.instance({"card"}).fields, "Text") == payload, "text did not round trip");
    check(calls == 3, "extension or inspection invoked provider");
}

static void prompt(const std::string& root) {
    namespace fs = std::filesystem;
    const auto previous = fs::current_path();
    fs::current_path(root + "/tests/fixtures/annotations");

    World world(compile(parse("")));
    const auto ask = [&](const std::string& line) { return command(world, {}, line).text; };
    const auto direct = ask(R"($text."arrival.txt")");
    includes(direct, "Beyond the dunes");
    check(world.bindings().empty(), "direct capture created a binding");
    check(ask("$text.'arrival.txt'") == direct, "quote styles disagree");
    ask(R"(saved : $text."arrival.txt")");
    includes(ask("@saved"), direct.substr(3));
    rejects([&] { ask("$text.arrival.txt extra"); }, "<input>: unexpected token extra");
    fs::current_path(previous);
}

static void files(const std::string& root) {
    const auto path = root + "/tests/fixtures/annotations/encounter.strix";
    World world(compile(readFiles({path})));
    const auto& text = get<std::string>(world.instance({"South"}).fields, "Description");
    check(text == "Beyond the dunes, a scout calls out, \"Who's there?\"\n", "changed file contents");

    rejects([] { parse(":: Thing _\n Name : $missing.name"); }, "test:2: unknown external source $missing");
    rejects([] { parse(":: Thing _\n Name : $text."); }, "test:2: expected an external key or quoted path");
    try {
        parse(":: Thing _\n Name : $text.\"../lineage.strix\"", path);
        throw std::runtime_error("escaped source directory");
    } catch (const std::runtime_error& error) {
        includes(error.what(), "escapes the source directory");
    }
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        providers();
        prompt(argv[1]);
        files(argv[1]);
    });
}
