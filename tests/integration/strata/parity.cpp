// Compare both evaluators against the same declarations, inspection output
// and live changes. A preview must predict an effect without applying it.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inspection/reports/inspect.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

static std::string state(const World& world) {
    std::ostringstream out;
    inspect(out, world);
    return out.str();
}

static std::string view(const World& world, const std::string& name) {
    std::ostringstream out;
    inspect(out, world.rules(), name);
    return out.str();
}

static std::string forecast(const World& world, const std::string& action, const InstanceId& id) {
    std::ostringstream out;
    preview(out, world, action, id);
    return out.str();
}

static void lifeBoundaries(World& world) {
    for (Number full : {5, 10, 15}) {
        for (Number life = -1; life <= full + 1; ++life) {
            const auto data = "; _ ^Player\nName : \"sample\"\nLife : " + std::to_string(life) +
                              "\nFullLife : " + std::to_string(full) + "\nWard : 0";
            const auto id = world.instantiate(parse(data).front());
            check(world.matches("Alive", id) == (life > 0), "incorrect Alive boundary");
            check(world.matches("Critical", id) == (life == 0), "incorrect Critical boundary");
            check(world.matches("Dead", id) == (life < 0), "incorrect Dead boundary");

            const bool eligible = world.eligibility("Heal", id).accepted();
            check(eligible == (life > 0 && life < full), "incorrect eligibility boundary");
            if (!eligible) continue;

            world.apply("Heal", id);
            const auto& fields = world.instance(id).fields;
            check(get<Number>(fields, "Life") == life + 5, "changed the amount healed");
            check(get<Number>(fields, "FullLife") == full, "changed the player's full Life");
            check(world.eligibility("Alive", id).accepted(), "lost guaranteed membership");
        }
    }
}

static void duel(const std::string& dir, const UniverseSource& source) {
    const auto game = duelFixture(dir);
    World native(compile(game));
    World authored(compile(game, source));

    check(view(native, "Filter").find("Native (Strix)") != std::string::npos, "lost native filter");
    check(view(authored, "Filter").find("Native (Strix)") != std::string::npos, "Strata replaced Filter");
    check(view(authored, "Filter").find("where : ^Predicate") != std::string::npos, "hidden filter");
    check(view(authored, "Action").find("change : ^Mutation") != std::string::npos, "hidden proposal");
    check(view(authored, "Action").find("Hit ^Action") != std::string::npos, "lost reverse edges");
    check(view(authored, "Predicate").find("where : ^Predicate") != std::string::npos, "hidden clause source");
    check(!authored.rules().functions.count("Action.Change"), "universe leaked into game");
    check(view(native, "Player") == view(authored, "Player"), "different field requirements");

    for (auto* world : {&native, &authored}) {
        rejects([&] { world->apply("Heal", {"Ada"}); }, "Ada not Wounded");
    }
    for (const auto& step : std::vector<std::pair<std::string, InstanceId>>{
             {"Hit", {"Ada"}}, {"Hit", {"Bea"}}, {"Heal", {"Ada"}}}) {
        const auto& [action, id] = step;
        const auto before = state(authored);
        check(forecast(native, action, id) == forecast(authored, action, id), "different previews");
        check(state(authored) == before, "preview wrote a field");

        native.apply(action, id);
        authored.apply(action, id);
        check(state(native) == state(authored), "different resulting state");
        for (const auto* name : {"Player", "Alive", "Critical", "Dead", "Wounded"}) {
            check(native.find(name) == authored.find(name), "different results for " + std::string(name));
        }
    }
    rejects([&] { authored.apply("Heal", {"Bea"}); }, "Bea not Wounded <- not Alive");

    lifeBoundaries(native);
    lifeBoundaries(authored);
}

static void discovery(const std::string& dir, const UniverseSource& source) {
    const auto path = dir + "/discovery/";
    World world(compile(readFiles({path + "sentry.strix", path + "target.strix"}), source));
    const auto initial = world.rules().universe;
    if (source) check(initial == source, "replaced supplied universe");
    const auto before = view(world, "Operative");
    check(before.find("Morale : ^Integer") != std::string::npos, "lost field requirement");

    const auto target = [&] {
        return std::get<Reference>(world.call("TargetOf", {InstanceId{"tower"}}));
    };
    check(target().name == "Operative", "reading a relationship forced its target");
    check(!world.rules().symbols.find("Operative")->defined(), "reading completed a missing type");
    world.extend(parse(":: Identity -> _\ninput : _\n-> input"));
    check(std::get<Reference>(world.call("Identity", {target()})) == target(), "passing forced a reference");
    rejects([&] { world.create("Recharge"); }, "<create>: unknown definition ^Recharge");
    rejects([&] { world.apply("Suppress", {"tower"}); }, "Suppress.target -> ^Operative [undefined]");

    world.apply("Recharge", {"tower"});
    world.extend(readFiles({dir + "/discovery/operative.strix"}));
    check(target().name == "Operative", "loading a declaration changed the reference");
    check(std::get<Reference>(world.call("TargetOf", {Reference{"Sentry"}})) == target(),
          "definition and its live instance saw different abilities");
    check(world.rules().universe == initial, "load changed universe");
    world.apply("Suppress", {"scout"});
    check(get<Number>(world.instance({"scout"}).fields, "Morale") == 5, "late selector");
    check(get<Number>(world.instance({"tower"}).fields, "Charge") == 3, "lost live state");
}

static void bounds(const UniverseSource& source) {
    const auto game = parse(R"(:: Bin _
Count : ^Integer
:: Empty ^Filter
is : ^Bin
where : Count == 0
:: Add ^Action
target : ^Bin
change : Count + 1
:: Other _
; other ^Other
; empty ^Bin
Count : 0
; full ^Bin
Count : 2147483647
)");
    World world(compile(game, source));
    check(world.find("Empty") == std::vector<InstanceId>{{"empty"}}, "equality or ancestry");
    const auto before = state(world);
    rejects([&] { world.preview("Add", {"full"}); }, "integer overflow on Count");
    rejects([&] { world.apply("Add", {"full"}); }, "integer overflow on Count");
    rejects([&] { world.apply("Add", {"other"}); }, "other not Bin");
    check(state(world) == before, "failed proposal changed world");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "missing project root");
        const std::string root = argv[1];
        const auto source = std::make_shared<strata::Universe>(readFiles({root + "/universes/strata.strix"}));
        duel(root, source);
        discovery(root + "/tests/fixtures", {});
        discovery(root + "/tests/fixtures", source);
        bounds(source);
    });
}
