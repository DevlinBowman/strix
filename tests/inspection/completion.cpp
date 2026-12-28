// Exercise history, live token completion and prompt layout through ordinary
// browser keys. None of the editing gestures may be treated as submission.
#include "compiler/compile.hpp"
#include "terminal.hpp"

using namespace inspection_test;

static void history(World world) {
    auto log = std::make_shared<InputLog>();
    Model model(world, {}, log);
    press(model, ":");
    model.key(up, 19);
    check(model.input.empty(), "empty log recalled text");

    press(model, "Heal Ada\n:Hit Ada\n:part");
    model.key(up, 19);
    check(model.input == "Hit Ada", "did not recall newest command");
    model.key(up, 19);
    model.key(up, 19);
    check(model.input == "Heal Ada", "missed refused command or wrapped past start");
    model.key(down, 19);
    check(model.input == "Hit Ada", "did not advance through history");
    model.key(down, 19);
    check(model.input == "part", "lost draft");

    model.key(up, 19);
    press(model, "\177\177\177Bea\033");
    check(log->entries().size() == 2 && log->at("2").input == "Hit Ada", "edited saved input");
    check(!world.instance({"Bea"}).changed(), "cancel ran a command");
    press(model, ":");
    model.key(up, 19);
    press(model, "\n");
    check(log->entries().size() == 3 && world.matches("Critical", {"Ada"}), "did not submit once");

    press(model, "a/H");
    model.key(up, 19);
    check(model.input == "H", "search recalled a command");
}

static void arrows(World world) {
    auto log = std::make_shared<InputLog>();
    Model model(world, {}, log);
    press(model, "; Ada\n:Hit ");
    includes(frame(model), "Up/Down 1/2");

    model.key(down, 19);
    check(model.choice == 1 && model.input == "Hit ", "Down changed the draft");
    model.key(up, 19);
    check(model.choice == 0 && model.input == "Hit ", "Up recalled history over hints");
    model.key(up, 19);
    press(model, "\t");
    check(model.input == "Hit Bea", "Tab missed the wrapped selection");
    check(log->entries().size() == 1 && !world.instance({"Bea"}).changed(), "navigation submitted");

    press(model, "\033:");
    model.key(down, 19);
    check(model.choice == 1, "empty prompt cannot enter suggestions");
    model.key(up, 19);
    model.key(up, 19);
    check(model.input == "; Ada", "empty prompt lost history");
    press(model, "\177\177\177");
    model.key(down, 19);
    check(model.choice == 1 && model.input == "; ", "editing did not restore suggestions");

    press(model, "\033@");
    for (int i = 0; i < 6; ++i) model.key(down, 19);
    check(model.choice == 6, "failed to scroll beyond visible hints");
    includes(frame(model, 50, 12), model.hints.items.at(6).word);
}

static void targets(World world) {
    auto model = browserFor(world);
    press(model, ":hea");
    includes(frame(model), "Heal");
    includes(frame(model, 40, 10), "Tab Complete");
    includes(frame(model, 40, 10), "Enter Run");
    press(model, "\t");
    check(model.input == "Heal ", "prefix did not complete with correct casing");
    check(model.hints.items.size() == 1 && model.hints.items.front().word == "Bea", "unavailable target");
    press(model, "\t");
    check(model.input == "Heal Bea" && !world.instance({"Bea"}).changed(), "completion executed");

    press(model, "\033:Hit Ada\n::preview Heal ");
    check(model.hints.items.size() == 2, "did not refresh eligible targets");
    model.key(right, 19);
    press(model, "\t");
    check(model.input == ":preview Heal Bea", "lost selected completion or prefix");
    press(model, "\n:RemainingLife ");
    check(model.hints.items.size() == 2, "lost live function arguments");
    press(model, "\033:Hit Bea\n:RemainingLife ");
    check(model.hints.items.size() == 1 && model.hints.items[0].word == "Ada", "ignored membership");

    press(model, "\033@Ada.L\t");
    check(model.input == "@Ada.Life", "failed address completion");
    press(model, "\033;Ada Fu\t");
    check(model.input == "; Ada FullLife", "failed field completion");
    press(model, "\033:? Wou\t");
    check(model.input == "? Wounded", "failed selector completion");
    press(model, "\033:? ^Wou\t");
    check(model.input == "? ^Wounded", "lost the concept marker in a question");
    press(model, "\033::log ");
    check(model.hints.items.size() == 3, "canceled input reached the log");
}

static void arguments(World world) {
    world.extend(parse(R"(:: Spend ^Action
    target : ^Player
    amount : ^Integer
    change : Life - amount
:: Flag -> ^Boolean
    text : ^String
    value : ^Boolean
    -> value
)"));
    auto model = browserFor(world);
    press(model, "a/Spend\n\np");
    includes(frame(model), "amount : ^Integer");
    press(model, "@Ada.L\t");
    includes(frame(model), "Enter Preview");
    check(model.input == "@Ada.Life", "lost preview argument");
    press(model, "\n");
    check(model.mode == Mode::confirm && !world.instance({"Ada"}).changed(), "skipped confirmation");

    press(model, "\033:Flag \"two words\" f\t");
    check(model.input == "Flag \"two words\" false", "split quoted argument");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing source root");
        World world(compile(duelFixture(std::string(argv[1]))));
        history(world);
        arrows(world);
        targets(world);
        arguments(world);
    });
}
