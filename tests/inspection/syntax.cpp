// Check actual paint spans. Moving the cursor, following a reference or
// evaluating a condition must preserve the meaning and color of each name.
#include "compiler/compile.hpp"
#include "terminal.hpp"
#include "language/universe/universe.hpp"

using namespace strix;
using namespace strix::browser;
using namespace inspection_test;

static Style find(const Model& model, std::optional<int> row, const std::string& word, bool rightPane = false) {
    std::optional<Style> result;
    draw(model, 100, 32, [&](int y, int x, const std::string& text, Style style) {
        if (result || (row && y != *row)) return;
        if ((x > 37) == rightPane && text == word) result = style;
    });
    check(result.has_value(), "missing paint for " + word + (row ? " at " + std::to_string(*row) : ""));
    return *result;
}

static void duel(const std::string& root) {
    World world(compile(duelFixture(root)));
    auto model = browserFor(world);
    const auto player = find(model, 3, "Player");
    check(player.selected && player.tone == Tone::link, "selected type lost its color");
    check(find(model, {}, "Vitality").tone == Tone::filter, "state group color");
    check(find(model, {}, "Alive").tone == Tone::filter, "filter color");
    check(find(model, {}, "Dead").tone == Tone::filter, "complementary filter color");
    check(find(model, {}, "Hit").tone == Tone::action, "action color");
    check(find(model, {}, "Revive").tone == Tone::action, "assignment action color");
    check(find(model, {}, "Ada").tone == Tone::instance, "instance color");
    check(find(model, 5, "Life", true).tone == Tone::field, "field color");

    press(model, "jjj");
    const auto moved = find(model, 3, "Player");
    check(!moved.selected && moved.tone == player.tone, "selection replaced identity color");
    check(find(model, 5, "Alive", true).tone == Tone::filter, "first state color");
    check(find(model, 6, "Critical", true).tone == Tone::filter, "second state color");
    check(find(model, 7, "Dead", true).tone == Tone::filter, "third state color");
    check(find(model, 5, ">", true).tone == Tone::operation, "operator color");
    check(find(model, 5, "0", true).tone == Tone::number, "number color");

    for (char c : std::string("aj\n")) model.key(c, 27);
    check(find(model, 3, ";").tone == Tone::pass, "eligible marker");
    check(find(model, 3, "Bea").tone == Tone::instance, "eligible subject lost identity");
    check(find(model, 4, "Wounded").tone == Tone::filter, "requirement lost identity");
    check(find(model, 4, "Wounded", true).tone == Tone::filter, "selector lost identity");
    check(find(model, 10, "\"Bea\"", true).tone == Tone::literal, "quoted text became a live ID");

    for (char c : std::string(":Hit Ada\nk")) model.key(c, 27);
    check(find(model, 3, "Ada").selected, "missing newly eligible subject");
    check(find(model, 3, ";").tone == Tone::pass, "stale eligibility");
    check(find(model, 19, "Wounded", true).tone == Tone::filter, "stale refusal");
    model.key('p', 27);
    check(find(model, 3, "Heal").tone == Tone::action, "preview action");
    check(find(model, 3, "Ada").tone == Tone::instance, "preview subject");

    for (char c : std::string("\033:Hit Ada\n:Heal Ada\n")) model.key(c, 27);
    check(find(model, 2, "Heal", true).tone == Tone::action, "lost the attempted action");
    check(find(model, 4, "Ada", true).tone == Tone::instance, "lost the subject");
    check(find(model, 5, "FullLife", true).tone == Tone::field, "marked an unread value");
    check(find(model, 6, "*", true).tone == Tone::accent, "lost the change marker");
    check(find(model, 6, "0", true).tone == Tone::error, "lost the decisive value");
    check(find(model, 7, "Name", true).tone == Tone::field, "marked an unrelated field");
    check(find(model, 11, "Wounded", true).tone == Tone::accent, "lost the action dependency");
    check(find(model, 12, "Life", true).tone == Tone::dim, "change appeared evaluated");
    check(find(model, 15, "Alive", true).tone == Tone::accent, "lost the filter dependency");
    check(find(model, 16, "Life", true).tone == Tone::dim, "skipped comparison appeared evaluated");
    check(find(model, 20, "Alive", true).tone == Tone::error, "missed the decisive filter");
    check(find(model, 20, "Life", true).tone == Tone::error, "missed the decisive comparison");
    check(find(model, 21, "Critical", true).tone == Tone::pass, "lost selected outcome");
    check(find(model, 21, "Life", true).tone == Tone::pass, "missed second comparison");
    check(find(model, 22, "Dead", true).tone == Tone::accent, "lost an evaluated alternative");

    press(model, "u@Heal\n");
    check(find(model, {}, "Heal", true).tone == Tone::action, "command inherited universe scope");
    press(model, " ");
    check(model.cursor.section == Section::universe, "closing the result left the universe");
    press(model, "i ");
    check(find(model, {}, "Ada", true).tone == Tone::instance, "detail lost instance color");
}

static void inventory(const std::string& root) {
    const auto files = readFiles({root + "/tests/fixtures/inventory/universe.strix"});
    const auto data = readFiles({root + "/tests/fixtures/inventory/stock.strix"});
    World world(compile(data, std::make_shared<strata::Universe>(files)));
    auto model = browserFor(world);

    check(find(model, {}, "Low").tone == Tone::filter, "hard-coded Filter");
    check(find(model, {}, "Take").tone == Tone::action, "hard-coded Action");
    for (char c : std::string("u/Exclusion\n")) model.key(c, 27);
    check(find(model, 3, "Exclusion").tone == Tone::filter, "lost supplied contract");
    check(find(model, 6, "@", true).tone == Tone::definition, "lost reference marker");
    check(find(model, 6, "Excludes", true).tone == Tone::function, "lost function identity");
}

static void literal() {
    World world(compile({}));
    const std::string line = R"(Name : "a \" ^NotAType # 23" true # ; Ada)";
    std::string rendered;
    std::map<std::string, Tone> tokens;
    highlight(world, false, line, [&](std::string_view word, Tone tone) {
        rendered += word;
        tokens.emplace(word, tone);
    });

    check(rendered == line, "styling modified source");
    check(tokens.at(R"("a \" ^NotAType # 23")") == Tone::literal, "split an escaped string");
    check(tokens.at("true") == Tone::boolean, "boolean color");
    check(tokens.at("# ; Ada") == Tone::dim, "styled a comment as code");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing root");
        duel(argv[1]);
        inventory(argv[1]);
        literal();
    });
}
