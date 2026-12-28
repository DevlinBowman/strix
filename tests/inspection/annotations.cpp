// Inspection owns these facts. Changing or removing them must leave instance data and decisions intact.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "inspection/annotations.hpp"

using namespace inspection_test;

static void encounter(const std::string& root) {
    World world(compile(readFiles({root + "/tests/fixtures/annotations/encounter.strix"})));
    const auto ask = [&](const std::string& line) { return command(world, {}, line).text; };

    auto browser = browserFor(world);
    press(browser, ":? %Bal\t\n");
    includes(browser.overlay.text, "[2] @Player.Life @Scout.Hits");
    press(browser, "\033:@Player.Life.-Re\t\n");
    includes(browser.overlay.text, "remaining health");

    includes(ask("? %Balance"), "[2] @Player.Life @Scout.Hits");
    includes(ask("? %Harbor and %Review"), "[1] @Scout");
    includes(ask("? %Harbor and not %Review"), "[0]");
    includes(ask("? (%Leader or %Harbor) ?count"), "-> 2");
    includes(ask("? ^Player and %Harbor"), "[1] @South");
    includes(ask("? %Character and ^Player ?count"), "-> 2");
    includes(ask("? _.Life % 2 == 0"), "[2]");
    includes(ask("@Scout.%Review"), "Check opening damage");
    includes(ask("@Player.Life.-Reason"), "remaining health");
    includes(ask("@South.Life.-Reason"), "remaining health");
    includes(ask("@South.%Review"), "Check opening damage");
    includes(ask("@South.-Source"), "Scout encounter");
    includes(ask("@Damage.change.-Message"), "attack lands");
    includes(ask("@Scout.-Message"), "Beyond the dunes");
    includes(ask("@Scout.-Source"), "Scout encounter");
    includes(ask("@Scout"), "% Harbor | Review : ");
    includes(ask("@South.-CurrentLife"), "-> 10");
    excludes(ask(":state"), "CurrentLife");
    excludes(ask(":state"), "Balance");
    check(!world.rules().symbols.find("Review"), "tag became a symbol");
    check(!world.instance({"South"}).find("Leader"), "tag became a field");
    check(!world.instance({"South"}).find("Message"), "metadata became a field");

    ask("South.Hits >> Damage South _");
    const auto value = inspection::annotation(world, "South.-CurrentLife");
    check(std::get<Scalar>(value) == Scalar{4}, "metadata did not follow the live read");
    rejects([&] { ask("@South.-Unknown"); }, "unknown annotation @South.-Unknown");
}

static void liveRows() {
    World world(compile(parse(R"(:: Part _
    Units : ^Integer
        - Meaning : "per use"

:: Kit _
    - Meaning : "a kit"
    + Parts : ^Part

:: Pair ^Kit
    + Parts :
        First : ^Part
            - Meaning : "original first"
            Units : 1
        Second : ^Part
            - Meaning : "original second"
            % Review
            Units : 2

; copy ^Pair
    - Meaning : "this copy"
    + Parts : @Pair.Parts.Second | @Pair.Parts.First
)")));
    const auto ask = [&](const std::string& address) { return command(world, {}, address).text; };
    includes(ask("@copy.-Meaning"), "this copy");
    includes(ask("@copy.Parts.First.-Meaning"), "original first");
    includes(ask("@copy.Parts.Second.Units.-Meaning"), "per use");
    includes(ask("@copy.Parts.Second.%Review"), "true");
    includes(ask("@copy.Parts.1.-Meaning"), "original second");
    includes(ask("@copy.Parts.-1.-Meaning"), "original first");
    includes(ask("@copy.Parts.1.Units.-Meaning"), "per use");
    includes(ask("@Pair.Parts.2.%Review"), "true");
    rejects([&] { ask("@copy.Parts.1..-Meaning"); }, "unknown annotation @copy.Parts.1..-Meaning");
    rejects([&] { ask("@copy.Parts..1.-Meaning"); }, "unknown annotation @copy.Parts..1.-Meaning");
    rejects([&] { ask("@copy.Parts.3.-Meaning"); }, "<inspection>: collection index out of range");
    includes(ask("? %Review"), "[1] @Pair.Parts.Second");
    excludes(ask(":state"), "original first");

    auto browser = browserFor(world);
    press(browser, ":@copy.Parts.Second.-Mea\t");
    check(browser.input == "@copy.Parts.Second.-Meaning", "live row note completion gave " + browser.input);
    press(browser, "\033:@copy.Parts.1.-Mea\t");
    check(browser.input == "@copy.Parts.1.-Meaning", "position note completion gave " + browser.input);
}

static void inlineEntries() {
    World world(compile(parse(R"(:: Scout _
    % Harbor | Review : 'Don\'t split | this' | Ready
    Life : ^Integer
        - Reason : "Two | parts: one note" | Price : '$not.a.capture'
        % Balance|Priority:3
)")));
    const auto read = [&](const std::string& path) {
        return std::get<Scalar>(inspection::annotation(world, path));
    };
    check(read("Scout.%Review") == Scalar{std::string{"Don't split | this"}}, "lost single-quoted text");
    check(read("Scout.%Ready") == Scalar{true}, "lost final bare tag");
    check(read("Scout.Life.-Reason") == Scalar{std::string{"Two | parts: one note"}}, "split quoted pipe");
    check(read("Scout.Life.-Price") == Scalar{std::string{"$not.a.capture"}}, "captured quoted dollar");
    check(read("Scout.Life.%Priority") == Scalar{3}, "lost numeric value");
    includes(command(world, {}, "? %Balance and %Priority").text, "[1] @Scout.Life");

    rejects([] { parse(":: A _\n% First || Last"); }, "test:2: empty annotation item");
    rejects([] { parse(":: A _\n    -Reason : 1"); }, "test:2: expected a space after - before the metadata name");
    rejects([] { parse(":: A _\n- One : 1 | Two"); }, "test:2: expected an annotation value");
    rejects([] { parse(":: A _\n% First | Key : 'broken"); }, "test:2: unclosed annotation string");
}

static void attachments() {
    const auto plain = parse(":: Node _\n; a ^Node\n    Peer -> @b\n; b ^Node");
    World baseline(compile(plain));
    World world(compile(parse(R"(+ ids : @a | @b
    % Batch

:: Node _
    - Note : @NotYetDefined
; a ^Node
    Peer -> @b
        % Link
        - Why : "A directed link"
; b ^Node
    - Why : "The linked node"
    - Meaning : "The destination"
)")));
    check(world.instance({"a"}).fields == baseline.instance({"a"}).fields, "annotation changed a link");
    check(!world.rules().symbols.find("NotYetDefined"), "metadata introduced a dependency");
    includes(command(world, {}, "@a.Peer.-Why").text, "directed link");
    includes(command(world, {}, "@a.Peer.-Meaning").text, "The destination");
    world.extend(parse(":: Later _\n    % Link"));
    const auto links = inspection::tagged(world, "%Link");
    check(links == std::vector<std::string>{"Later", "a.Peer"}, "extension lost an attachment");
    includes(command(world, {}, "? %Batch").text, "@ids");

    world.extend(parse("@b.Other -> @a\n    % External"));
    includes(command(world, {}, "? %External").text, "@b.Other");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected repository root");
        encounter(argv[1]);
        liveRows();
        inlineEntries();
        attachments();
    });
}
