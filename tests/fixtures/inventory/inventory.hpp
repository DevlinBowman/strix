// The inventory host exposes a transfer as one decision. Receipts describe
// completed work and are never accepted as instructions to move more stock.
#pragma once

#include "runtime/world.hpp"
#include <utility>

namespace inventory {

using namespace strix;

struct Delivery {
    Change debit;
    Change credit;
};

class Inventory {
public:
    explicit Inventory(const Program& program) : world(program) {}

    const World& state() const { return world; }

    Delivery preview(const InstanceId& from, const InstanceId& to) const {
        auto trial = world;
        return moveStock(trial, from, to);
    }

    Delivery transfer(const InstanceId& from, const InstanceId& to) {
        auto trial = world;
        auto delivery = moveStock(trial, from, to);
        world = std::move(trial);
        return delivery;
    }

private:
    World world;

    static Delivery moveStock(World& trial, const InstanceId& from, const InstanceId& to) {
        auto debit = trial.apply("Take", from);
        const auto taken = -debit.delta();
        if (taken <= 0 || taken > std::get<Number>(debit.single().before)) throw std::runtime_error("invalid withdrawal");

        auto credit = trial.apply("Receive", to, {static_cast<Number>(taken)});
        if (credit.delta() != taken) throw std::runtime_error("insufficient capacity");

        return {std::move(debit), std::move(credit)};
    }
};

} // namespace inventory
