// Give the prompt and the browser one ordered record of submitted requests.
// A log lookup and an abandoned edit never become new inputs.
#include "application/session/log.hpp"
#include "application/session/commands.hpp"

#include <algorithm>
#include <sstream>

namespace strix {

const InputRecord& InputLog::at(const std::string& number) const {
    const auto found = std::find_if(records.begin(), records.end(), [&](const InputRecord& entry) {
        return std::to_string(entry.number) == number;
    });
    if (found == records.end()) throw std::runtime_error("no input " + number);

    return *found;
}

Report InputLog::run(const std::string& line, const Request& request) {
    records.push_front({++sequence, line});
    if (records.size() > limit) records.pop_back();

    auto& entry = records.front();
    try {
        auto result = request(entry);
        if (entry.evidence.text.empty()) entry.append(result);
        return result;
    } catch (const Refusal& error) {
        entry.failed = true;
        entry.append(trace(error));
        throw;
    } catch (const std::runtime_error& error) {
        entry.failed = true;
        entry.append({strix::report(error) + "\n", {{0, Emphasis::failure}}});
        throw;
    }
}

Report InputLog::submit(World& world, const ShowInstance& show, const std::string& line) {
    std::istringstream input(line);
    std::string verb, number, extra;
    if (!(input >> verb)) return {};

    if (verb == ":log") {
        if (input >> number) {
            if (input >> extra) throw std::runtime_error("expected :log [number]");
            return at(number).evidence;
        }

        std::ostringstream out;
        for (const auto& entry : records) out << entry.heading() << '\n';
        if (records.empty()) out << "(none)\n";
        return {out.str()};
    }

    return run(line, [&](InputRecord& record) {
        return command(world, show, line, &record);
    });
}

} // namespace strix
