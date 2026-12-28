// Check repeated, refused and previewed transfers against the same Strix
// declarations, including a failed delivery followed by a smaller retry.
#include "compiler/compile.hpp"
#include "check.hpp"
#include "inventory/inventory.hpp"
#include "language/universe/universe.hpp"

using namespace inventory;

static Number count(const Inventory& stock, const InstanceId& id) {
    return get<Number>(stock.state().instance(id).fields, "Count");
}

static void balances(const Inventory& stock, Number ink, Number bin, Number full) {
    check(count(stock, {"ink"}) == ink, "wrong ink balance");
    check(count(stock, {"bin"}) == bin, "wrong bin balance");
    check(count(stock, {"full"}) == full, "wrong second bin balance");
}

static void repeated(Inventory stock) {
    const auto* rules = &stock.state().rules();
    const auto population = stock.state().instances().size();
    const auto forecast = stock.preview({"ink"}, {"bin"});
    check(forecast.credit.delta() == 5, "wrong forecast");
    balances(stock, 6, 0, 9);

    const auto first = stock.transfer({"ink"}, {"bin"});
    balances(stock, 1, 5, 9);
    const auto second = stock.transfer({"ink"}, {"bin"});
    balances(stock, 0, 6, 9);

    check(second.credit.delta() == 1 && second.debit.delta() == -1, "reused the forecast");
    check(first.credit.delta() == 5 && first.debit.delta() == -5, "lost the first result");
    check(first.credit.single().after == second.credit.single().before, "broken continuity");
    check(&stock.state().rules() == rules, "recompiled rules");
    check(stock.state().instances().size() == population, "leaked a result into the World");

    rejects([&] { stock.transfer({"ink"}, {"bin"}); }, "ink not Stocked");
    balances(stock, 0, 6, 9);
    std::cout << "Ink 6 -> 1 -> 0, bin 0 -> 5 -> 6. Retained credits "
              << first.credit.delta() << " and " << second.credit.delta() << ".\n";
}

static void retry(Inventory stock) {
    rejects([&] { stock.preview({"ink"}, {"full"}); }, "insufficient capacity");
    rejects([&] { stock.transfer({"ink"}, {"full"}); }, "insufficient capacity");
    balances(stock, 6, 0, 9);

    stock.transfer({"ink"}, {"bin"});
    stock.transfer({"ink"}, {"full"});
    balances(stock, 0, 5, 10);
    std::cout << "One free slot refused five, then accepted one.\n";
}

int main(int argc, char** argv) {
    return verify([&] {
        check(argc == 2, "expected Strix root");
        const auto path = std::string(argv[1]) + "/tests/fixtures/inventory/";
        const auto universe = std::make_shared<strata::Universe>(readFiles({path + "universe.strix"}));
        const auto source = readFiles({path + "stock.strix", path + "receive.strix"});
        const auto program = compile(source, universe);

        Inventory stock(program);
        repeated(stock);
        retry(stock);

        const auto pens = stock.transfer({"pen"}, {"bin"});
        check(pens.debit.single().proposed == Scalar{-3} && pens.credit.delta() == 2, "used requested quantity");
        check(count(stock, {"pen"}) == 0 && count(stock, {"bin"}) == 2, "limited stock");
        std::cout << "Pen 2 -> 0, bin 0 -> 2.\n";
    });
}
