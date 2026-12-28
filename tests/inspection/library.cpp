// Verify native operation discovery, typed composition and iteration without adding World entities.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "standard/library.hpp"

#include <filesystem>

using namespace inspection_test;

static void calls() {
    World world(compile(parse(R"(parts : S.string.split "red,,red," ","
+ words : "hello" | "world"

:: Describe -> ^String
    text : ^String
    pieces : ^Strix.string.split text ","
    -> S.string.join pieces " / "

:: Pieces -> + ^String
    text : ^String
    -> S.string.split text ","

:: Together -> ^String
    + items : ^String
    -> S.string.join items "/"

:: Meaningful -> ^Boolean
    text : ^String
    -> S.string.length (S.string.trim text) > 0
)")));
    const auto run = [&](const std::string& line) { return command(world, {}, line).text; };
    check(world.instances().empty(), "created instances from native names");
    check(!world.rules().roles().count("S") && !world.rules().symbols.find("S.string.split"),
          "registered the library as an authored symbol");
    check(!world.rules().catalog.knows("S.print"), "inspection entered the catalog");
    check(run("^Strix") == run("S"), "library roots disagree");
    includes(run("^Strix"), "S.print <value>");
    includes(run("S.string"), "S.string.split");
    includes(run("@S.string.split"), "+ ^String");
    check(run("@Strix") == run("S"), "native library inspection");
    check(run("@Strix.print") == run("@S.print"), "long and short inspection disagree");
    check(run(R"(S.string.trim " text " ?type)") == "-> ^String\n", "native result type");
    excludes(run("S.string"), "S.print");

    check(world.call("Describe", {std::string{"red,blue"}}) == Scalar{std::string{"red / blue"}}, "local split");
    check(world.call("Meaningful", {std::string{"  "}}) == Scalar{false}, "nested native expression");
    check(world.call("S.string.length", {std::string{"a😀é"}}) == Scalar{3}, "UTF-8 length");
    const auto result = world.callValue("^Strix.string.split", {Scalar{std::string{"a::b"}}, Scalar{std::string{"::"}}});
    check(std::get<Ordered>(result) == Ordered{"a", "b"}, "native ordered result");

    check(run(R"(Pieces "a,b" ?count)") == "-> 2\n", "ordered function result");
    check(run("Together words") == "-> \"hello/world\"\n", "ordered function input");
    check(run(R"(S.print Together (Pieces "a,b"))") == "a/b\n", "nested authored calls");
    check(run("parts ?count") == "-> 4\n", "dropped an empty piece");
    check(run("parts >> S.print _") == "red\n\nred\n\n", "changed iteration order");
    check(run(R"(parts >> _ != "" >> ^Strix.print _)") == "red\nred\n", "lost predicate");
    check(run(R"(S.print S.string.join parts ",")") == "red,,red,\n", "failed round trip");
    check(run(R"(S.print S.string.join words " ")") == "hello world\n", "authored ordered values");
    check(run(R"(^Strix.print ^Strix.string.replace "a,b" "," "\n")") == "a\nb\n", "replace");
    check(run(R"(S.string.split "a::b::c" "::" >> S.string.contains _ "b" >> S.print _)") == "b\n",
          "filtering the result of a call");
    check(run(R"(S.string.split "a,b" "," ?count)") == "-> 2\n", "result suffix");
    check(run(R"(S.print S.string.trim "  ok\t")") == "ok\n", "trim");
    check(run(R"(S.string.split "x,\x1b[0m" "," >> S.print _)") == "x\n\\x1b[0m\n", "terminal escape");
    check(run("1 .. 3 >> S.print _") == "1\n2\n3\n", "changed range iteration");
}

static void files(const std::string& root) {
    auto program = compile(readFiles({root + "/tests/fixtures/annotations/library.strix"}));
    World world(program);
    const auto output = printStatements(world, program.output);
    check(output.text == "Beyond the dunes\na scout calls out\n\"Who's there?\"\n3\n", "arrival output");
    check(world.bindings().size() == 2, "output left a binding");

    const auto previous = std::filesystem::current_path();
    std::filesystem::current_path(root + "/tests/fixtures/annotations");
    const auto direct = command(world, {}, R"(S.string.split (S.string.trim $text.'arrival.txt') ", " >> S.print _)");
    std::filesystem::current_path(previous);
    check(direct.text + "3\n" == output.text, "file and prompt disagree");
}

static void errors() {
    World world(compile(parse("")));
    const auto fails = [&](const std::string& line, const std::string& expected) {
        try {
            command(world, {}, line);
        } catch (const std::runtime_error& error) {
            includes(error.what(), expected);
            return;
        }
        throw std::runtime_error("accepted " + line);
    };

    fails("1 .. 3 >> S.print _ ?count", "S.print must end the request");
    fails("print 5", "print [undefined]");
    fails("S.string.missing 1", "unknown standard operation");
    fails("S.string.split 1", "expects 2 arguments");
    fails("S.string.trim 1", "expected ^String");
    fails(R"(S.string.split "ab" "")", "nonempty delimiter");
    fails(R"(S.string.replace "ab" "" "a")", "nonempty search");
    fails("S.print (S.print 1)", "inspection statement");
    fails("S.print 1 .. 2 >> S.print 1", "expected >> S.print _");
    fails("S : 1 .. 2", "invalid binding S");
    rejects([] { parse("print 42"); }, "test:1: expected a declaration");
    rejects([] { compile(parse(":: S.string.trim _")); }, "test:1: reserved library name S.string.trim");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        calls();
        files(argv[1]);
        errors();
    });
}
