// Attribute each Deal to the call that issued it. Only Pulse's own hits
// fund Gain, even when an independent action uses the same Deal declaration.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"

using namespace strix;

struct Action {
    std::vector<Change> hits;

    void deal(World& world, const InstanceId& target, Number damage) {
        hits.push_back(world.apply("Deal", target, {damage}));
    }

    Number lost() const {
        std::int64_t total = 0;
        for (const auto& hit : hits) total -= hit.delta();

        if (total < 0 || total > INT32_MAX) throw std::runtime_error("invalid total loss");
        return static_cast<Number>(total);
    }
};

static Number life(const World& world, const InstanceId& id) {
    return get<Number>(world.instance(id).fields, "Life");
}

enum class Middle { nested, direct };

static Change cast(World& world, Middle owner, Number damage, bool capped) {
    auto trial = world;
    const auto limit = life(trial, {"right"});

    Action pulse;
    Action other;
    pulse.deal(trial, {"left"}, damage);
    auto& source = owner == Middle::direct ? pulse : other;
    source.deal(trial, {"middle"}, 1);
    pulse.deal(trial, {"right"}, damage);

    const auto total = pulse.lost();
    auto gain = capped ? trial.apply("LimitedGain", {"caster"}, {total, limit})
                       : trial.apply("Gain", {"caster"}, {total});
    world = std::move(trial);
    return gain;
}

static void exercise(World world, Middle owner, Number damage, bool capped, Number expected) {
    world.apply("Deal", {"left"}, {Number{3}});
    const auto first = cast(world, owner, damage, capped);
    check(life(world, {"caster"}) == expected && first.delta() == expected, "wrong payout");
    check(life(world, {"middle"}) == 11, "intervening hit disappeared");

    if (damage == 5) {
        check(life(world, {"left"}) == 8 && life(world, {"right"}) == 0, "wrong damage");
    }

    const auto second = cast(world, Middle::nested, 1, capped);
    const auto extra = damage == 5 ? 0 : 1;
    check(second.delta() == extra && life(world, {"caster"}) == expected + extra, "stale reward");
    std::cout << (owner == Middle::nested ? "Nested" : "Direct") << " damage " << damage
              << (capped ? " capped" : "") << " paid " << first.delta() << " then " << second.delta() << '\n';
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        const auto path = std::string(argv[1]) + "/tests/fixtures/inventory/universe.strix";
        const auto universe = std::make_shared<strata::Universe>(readFiles({path}));
        const World world(compile(readFiles({std::string(argv[1]) + "/tests/fixtures/pulse.strix"}), universe));

        exercise(world, Middle::nested, 5, false, 7);
        exercise(world, Middle::direct, 5, false, 8);
        exercise(world, Middle::nested, 5, true, 4);
        exercise(world, Middle::nested, 1, false, 1);
    });
}
