// Exercise the actual navigation, presentation and command paths without
// opening a terminal. Only a confirmed preview or explicit command may write.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace strix;
using namespace strix::browser;
using namespace inspection_test;

static void duel(const std::string& root) {
    World world(compile(duelFixture(root)));
    auto model = browserFor(world);
    const auto life = [&] { return get<Number>(world.instance({"Ada"}).fields, "Life"); };

    press(model, "o");
    const auto healthy = frame(model);
    includes(healthy, "Vitality : ^Alive");
    excludes(healthy, ":: Alive ^Filter");
    excludes(healthy, "^Critical");
    excludes(healthy, "^Dead");
    includes(healthy, "@Hit Ada");
    excludes(healthy, "Wounded");
    excludes(healthy, "Heal");

    press(model, ":Heal Ada\n");
    includes(model.overlay.text, "Heal Ada : false");
    includes(model.overlay.text, "    Life : 10");
    excludes(model.overlay.text, "* Life");
    includes(model.overlay.text, ":: Vitality ^Filter");
    press(model, "a");
    const auto actions = frame(model);
    includes(actions, "; Ada ^Player");
    includes(actions, "; Bea ^Player");
    includes(actions, "Enter Browse links (");
    includes(frame(model, 40, 10), "Space Details");
    press(model, "/heAl\n");
    check(model.rows.size() == 1, "filter did not narrow results");
    includes(model.detail().text, "where : Life < FullLife");
    includes(frame(model), "; Bea ^Player");
    excludes(frame(model), "; Ada");
    press(model, "\n");
    const auto candidates = frame(model);
    excludes(candidates, "; Ada");
    includes(candidates, "; Bea ^Player");
    includes(candidates, "Life : 5");
    includes(candidates, "Actions / :: Heal ^Action");
    includes(candidates, "Links from Heal");
    includes(candidates, "Space Trace");
    includes(candidates, ":: Heal ^Action");
    includes(candidates, "target : ^Wounded");
    includes(candidates, ":: Vitality ^Filter");
    includes(candidates, "where : Life < FullLife");
    for (const auto* extra : {"@Heal", "! Wounded", "Eligible", "Requires", "[satisfied]", "[failed]"}) {
        check(candidates.find(extra) == std::string::npos, "labels leaked into the source view");
    }
    press(model, " ");
    const auto trace = frame(model);
    includes(trace, "Space Summary");
    includes(trace, "Heal Bea : true");
    includes(trace, "Links from Heal");
    includes(trace, "\n  ; Bea ^Player");
    check(model.cursor.focus == Target{Kind::symbol, "Heal"}, "Space navigated away from Heal");
    includes(frame(model, 42, 10), "Links from Heal");

    const auto last = draw(model, 80, 10, [](int, int, const std::string&, Style) {});
    check(last > 0, "trace did not scroll");
    model.key(pageDown, pageSize(model.mode, 10), last);
    check(model.scroll > 0 && model.current()->target.name == "Bea", "paging moved the list");
    model.key(down, 19);
    check(model.mode == Mode::detail && model.scroll == 0, "moving lost detail mode or kept stale scroll");
    check(model.current()->target.name == "Wounded", "arrow did not move in the list");
    includes(frame(model), ":: Wounded ^Filter");
    excludes(frame(model), "Heal Bea : true");
    press(model, "k ");
    check(frame(model) == candidates, "Space failed to restore the original summary");

    press(model, "h");
    check(model.cursor.query == "heAl" && model.current()->target.name == "Heal", "lost position");

    press(model, "a\np");
    includes(frame(model), "Life : 10 -> 5");
    check(life() == 10 && model.mode == Mode::confirm, "preview committed");
    press(model, "\033y");
    check(life() == 10, "canceled preview retained authorization");
    press(model, "pyy");
    check(life() == 5, "confirmation must apply exactly once");

    press(model, "aj\n");
    includes(frame(model), "Life : 5");
    includes(model.detail().text, "Heal Ada : true");
    press(model, "o");
    includes(model.detail().text, "* Life : 5");
    includes(frame(model), "* ; Ada ^Player");
    includes(frame(model), "    ^Wounded");
    includes(frame(model), "@Heal Ada");
    press(model, "d/Ada\n");
    includes(model.detail().text, "Life : 10");
    press(model, "\n");
    includes(model.detail().text, "Life : 5");

    press(model, ":Heal Ada\n");
    includes(frame(model), "Life : 10");
    excludes(frame(model), "* Life");
    check(life() == 10, "command ran in a different world");
    press(model, "i\n");
    excludes(frame(model), "    ^Wounded");
    excludes(frame(model), "@Heal Ada");
    check(model.key('q', 10), "cannot quit");
}

static void changes(const std::string& root) {
    World world(compile(duelFixture(root)));
    auto model = browserFor(world);
    press(model, "o\njpy");
    check(model.current()->target.name == "Hit", "newly available rule displaced the selection");
    includes(frame(model), "@Heal Ada");
    press(model, "py");
    includes(frame(model), "^Critical");
    excludes(frame(model), ":: Alive ^Filter");
    excludes(frame(model), "@Heal Ada");
    includes(frame(model), ":: Hit ^Action");
    check(model.canPreview(), "lost Hit at zero Life");

    press(model, ":Heal Ada\n");
    const auto failed = model.overlay.text;
    includes(failed, "Heal Ada : false\n\n; Ada ^Player\n    FullLife : 10\n  * Life : 0\n    Name : \"Ada\"");
    excludes(failed, ":: Dead ^Filter");
    std::string indent;
    for (const auto* name : {"Heal", "Wounded", "Alive", "Player"}) {
        std::ostringstream body;
        source(body, world.rules().declaration(name));
        std::istringstream lines(body.str());
        std::string line;
        while (std::getline(lines, line)) includes(failed, "\n" + indent + line + "\n");
        indent += "    ";
    }
    includes(frame(model, 80, 24), "FullLife : ^Integer");
    includes(frame(model, 50, 12), "1-9/22");
    press(model, "::preview Heal Ada\n");
    check(model.overlay.text == failed, "preview gave a different refusal");
    press(model, "@Heal Ada\n");
    check(model.overlay.text == failed, "live inspection gave a different refusal");
    check(get<Number>(world.instance({"Ada"}).fields, "Life") == 0, "refused change wrote state");

    press(model, "@Dead Ada\n");
    includes(model.overlay.text, "Dead Ada : false");
    press(model, "@Critical Ada\n");
    includes(model.overlay.text, "Critical Ada : true");
    includes(model.overlay.text, ":: Vitality ^Filter");
    includes(model.overlay.text, "Critical : Life == 0");
    includes(model.overlay.text, "Alive : Life > 0");

    press(model, "a:Hit Ada\ng");
    includes(frame(model), "; Bea ^Player");
    excludes(frame(model), "; Ada");
    press(model, ":Hit Bea\n:Hit Bea\ng");
    includes(frame(model), "(none)");
}

static void incomplete(const std::string& root) {
    const auto path = root + "/tests/fixtures/discovery";
    World world(compile(readFiles({path + "/sentry.strix"})));
    auto model = browserFor(world);
    press(model, "e/Operative\n");
    includes(model.detail().text, "Undefined");
    includes(model.detail().text, "Morale : ^Integer");

    press(model, "::load " + path + "/operative.strix\n");
    includes(model.overlay.text, "No unresolved");
    press(model, "e");
    check(model.rows.empty(), "stale issue after load");
    press(model, "o/scout\n");
    includes(model.detail().text, "; scout ^Operative");
}

static void layouts() {
    World world(compile(parse(":: Item _\n; sample ^Item", "source\033[31m")));
    auto model = browserFor(world);
    includes(frame(model, 25, 8), "Resize");
    includes(frame(model, 42, 10), ":: Item _");
    press(model, " ");
    includes(frame(model), "source");
    includes(frame(model, 42, 10), "\n- :: Item _");
    includes(frame(model, 42, 10), "\n  ;   sample");
    includes(frame(model, 42, 10), "Space Summary");
    press(model, "\033/none\n");
    includes(frame(model), "No matches");
    press(model, "h");
    check(model.current(), "clearing filter did not restore list");

    std::ostringstream out;
    snapshot(out, world);
    includes(out.str(), "Strix Inspection");
    includes(out.str(), ":: Item _");
    includes(out.str(), "Instances (1)\n    :: Item _\n    ;   sample ^Item");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        duel(argv[1]);
        changes(argv[1]);
        incomplete(argv[1]);
        layouts();
    });
}
