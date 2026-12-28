// Exercise the authored Strata policies through Ada and Bea. The same ward
// must affect damage, direct loss and recovery in different ways.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "runtime/world.hpp"
#include "language/universe/universe.hpp"
#include "application/project/project.hpp"

using namespace strix;

static const InstanceId ada{"Ada"};
static const InstanceId bea{"Bea"};

static void protection(World world) {
    check(world.find("RaiseWard") == std::vector<InstanceId>{ada, bea}, "opening protection");
    check(world.find("BreakWard").empty(), "offered a missing ward");

    world.apply("RaiseWard", bea, {2});
    check(world.find("RaiseWard") == std::vector<InstanceId>{ada}, "exclusion leaked across players");
    rejects([&] { world.apply("RaiseWard", bea, {3}); }, "Bea not Unwarded");

    check(world.apply("Damage", bea, {2}).delta() == 0, "missed full prevention");
    check(world.apply("Damage", bea, {3}).delta() == -1, "missed partial prevention");
    check(world.apply("LoseLife", bea, {2}).delta() == -2, "ward prevented direct loss");
    check(world.apply("Damage", ada, {3}).delta() == -3, "ward protected the wrong player");

    const auto broken = world.apply("BreakWard", bea, {5});
    check(broken.single().after == Scalar{0} && broken.delta() == -2, "ward went below zero");
    check(world.matches("RaiseWard", bea), "ward could not be raised again");
    check(world.apply("Damage", bea, {2}).single().after == Scalar{0}, "broken ward still prevented damage");
}

static void exhaustion(World world) {
    world.apply("RaiseWard", bea, {2});
    const auto forecast = world.preview("Damage", bea, {9});
    const auto& hit = forecast.change;
    check(hit.single().before == Scalar{5} && hit.single().proposed == Scalar{-2}, "lost the ward reduction");
    check(hit.single().after == Scalar{0} && hit.delta() == -5, "counted excess damage as Life lost");
    check(world.matches("Wounded", bea), "preview changed Bea");

    const auto applied = world.apply("Damage", bea, {9});
    check(applied.single().before == hit.single().before && applied.single().after == hit.single().after, "preview disagreed with damage");
    check(world.matches("Critical", bea) && !world.matches("Dead", bea), "skipped Critical");
    check(!world.matches("RaiseWard", bea), "exclusion admitted a nonliving player");
    rejects([&] { world.apply("Restore", bea, {2}); }, "Bea not Wounded <- not Alive");

    world.apply("Revive", bea);
    const auto restored = world.apply("Restore", bea, {INT32_MAX});
    check(restored.delta() == 9 && restored.single().after == Scalar{10}, "recovery exceeded missing Life");
    check(!world.matches("Restore", bea), "offered recovery at full Life");
}

static void directions(World world) {
    check(world.apply("LoseLife", bea, {-2}).delta() == 0, "negative loss healed");
    check(world.apply("Restore", bea, {-2}).delta() == 0, "negative gain injured");
    check(world.apply("RaiseWard", ada, {-2}).delta() == 0, "granted negative protection");

    world.apply("Hit", bea);
    world.apply("Hit", bea);
    check(world.matches("Dead", bea), "bounded policies changed the original Hit");
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        const std::string root = argv[1];
        const auto match = readProject(root + "/tests/fixtures/duel");
        const auto rules = std::make_shared<strata::Universe>(readFiles(match.universe));
        const World world(compile(readFiles(match.world), rules));

        protection(world);
        exhaustion(world);
        directions(world);
    });
}
