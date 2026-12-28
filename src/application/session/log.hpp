// Own the bounded history of requests submitted through one interactive session.
#pragma once

#include "inspection/reports/evidence.hpp"

#include <deque>

namespace strix {

class InputLog {
public:
    static constexpr std::size_t limit = 256;
    using Request = std::function<Report(InputRecord&)>;

    const auto& entries() const { return records; }
    const InputRecord& at(const std::string& number) const;
    Report run(const std::string& line, const Request& request);
    Report submit(World& world, const ShowInstance& show, const std::string& line);

private:
    std::size_t sequence = 0;
    std::deque<InputRecord> records;
};

} // namespace strix
