// Retain observations from a single input so rendering history never replays it.
#pragma once

#include "inspection/reports/report.hpp"

namespace strix {

struct InputRecord {
    std::size_t number;
    std::string input;
    Report evidence = {};
    bool failed = false;

    std::string heading() const;
    void append(const Report& part);
    void applied(const Change& change);
    void previewed(const Preview& proposal);
    void observed(const expression::Function& function, const std::vector<Scalar>& arguments,
                  const Observation& result);
};

} // namespace strix
