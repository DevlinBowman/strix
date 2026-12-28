// Route interactive commands through one session for the editor, browser and line prompt.
#pragma once

#include "inspection/reports/report.hpp"

namespace strix {

void commands(std::ostream& out, const World& world);
Report printStatements(const World& world, const std::vector<Binding>& statements);
Report submitInput(World& world, const ShowInstance& show, const std::string& text,
                   Execution mode, InputRecord* record);
Report command(World& world, const ShowInstance& show, const std::string& line, InputRecord* record = nullptr);

} // namespace strix
