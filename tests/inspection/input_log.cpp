// Follow submitted commands across prompt and browser views. Reading a past
// invocation must preserve its values, evidence and position without replay.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void commands(const Document& game) {
    World world(compile(game));
    auto log = std::make_shared<InputLog>();
    log->submit(world, {}, "  ");
    log->submit(world, {}, "VitalityOf Ada");
    Model model(world, {}, log);
    press(model, "t:Heal Ada\n");
    const auto refusal = model.overlay;
    includes(refusal.text, "Heal Ada : false");
    check(log->entries().front().failed, "missed refusal");

    press(model, ":Hit Ada\n:Hit Ada\n:; Missing\n");
    includes(model.notice, "unknown instance Missing");
    includes(frame(model, 80), "t Input log");
    includes(frame(model), "5  ; Missing");
    includes(frame(model), "Enter/Space View entry");
    includes(frame(model), "unknown instance Missing");
    check(model.rows.size() == 5, "lost an input");
    press(model, "j");
    includes(frame(model), "Life : 5 -> 0");
    press(model, "j\n");
    includes(model.overlay.text, "Life : 10 -> 5");
    includes(model.overlay.text, "target : @Ada");
    includes(model.overlay.text, "Hit Ada : true");
    includes(model.overlay.text, ":: Vitality ^Filter");
    check(model.mode == Mode::detail, "input did not open");
    includes(frame(model), "5  ; Missing");
    includes(frame(model), "Space Summary");

    press(model, "h/heal\n");
    check(model.rows.size() == 1, "cannot filter inputs");
    const auto saved = model.detail();
    includes(saved.text, refusal.text);
    for (const auto& [line, mark] : refusal.lines) {
        check(saved.emphasis(line + 2) == mark, "lost the deciding check");
    }

    press(model, "hG");
    includes(model.detail().text, "subject : ; Ada");
    includes(model.detail().text, "@Ada.Vitality : ^Alive");
    includes(model.detail().text, "Life : 10");
    check(world.state("Vitality", {"Ada"}) == "Critical", "reading the log changed play");
    includes(log->submit(world, {}, ":log").text, "3  Hit Ada");
    check(log->submit(world, {}, ":log 2").text == saved.text, "prompt lost a browser refusal");
    check(log->entries().size() == 5, "log inspection logged itself");
}

static void keyboard(const Document& game) {
    World world(compile(game));
    auto model = browserFor(world);
    press(model, "t");
    includes(frame(model), "No entries");
    press(model, ":Hit Ada\033a\np\033t");
    check(model.rows.size() == 1, "cancel committed or logged an edit");
    includes(model.detail().text, "> :preview Hit Ada");
    includes(model.detail().text, "Wounded : false -> true");
    check(!world.instance({"Ada"}).changed(), "preview applied");

    press(model, "hpyyt");
    check(model.rows.size() == 3, "wrong number of preview and apply entries");
    includes(model.detail().text, "> Hit Ada");
    includes(model.detail().text, "Life : 10 -> 5");
    excludes(model.detail().text, "Wounded : false -> true");
    press(model, "j");
    includes(model.detail().text, "> :preview Hit Ada");
}

static void arguments(const Document& game) {
    World world(compile(game));
    world.extend(parse(R"(:: Spend ^Action
    target : ^Player
    amount : ^Integer
    change : Life - amount
)"));
    auto model = browserFor(world);
    press(model, "a/Spend\n\np@Bea.Life\nyt");
    includes(model.detail().text, "> Spend Ada @Bea.Life");
    includes(model.detail().text, "amount : 5");
    includes(model.detail().text, "Life : 10 -> 5");
    press(model, "j");
    includes(model.detail().text, "> :preview Spend Ada @Bea.Life");
}

static void retention(const Document& game) {
    World world(compile(game));
    InputLog log;
    for (std::size_t i = 0; i <= InputLog::limit; ++i) log.submit(world, {}, "; Ada Life");
    check(log.entries().size() == InputLog::limit, "unbounded history");
    rejects([&] { log.submit(world, {}, ":log 1"); }, "no input 1");
    check(log.at("2").number == 2, "renumbered a retained command");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        const auto game = duelFixture(std::string(argv[1]));
        commands(game);
        keyboard(game);
        arguments(game);
        retention(game);
    });
}
