// Feed source files to Strix and resume its linker when it yields.
// Each completed program runs in its own execution context.
#include "program.hpp"

#include "interpreter/evaluation.hpp"
#include "language/sequences/combine.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace bootstrap {
using namespace strix;

Value Program::call(const std::string& name, const std::vector<Value>& arguments) const {
    const Evaluation engine{module.functions, catalog, module.symbols};
    return engine.callValue(name, arguments);
}

Sources readSources(const std::vector<std::string>& files) {
    Sources sources;
    for (const auto& file : files) {
        if (!std::filesystem::is_regular_file(file)) throw std::runtime_error("expected a source file: " + file);

        std::ifstream stream(file);
        if (!stream) throw std::runtime_error("cannot open " + file);

        std::ostringstream contents;
        contents << stream.rdbuf();
        if (contents.bad() || stream.bad()) throw std::runtime_error("cannot read " + file);
        if (!sources.emplace(file, contents.str()).second) {
            throw std::runtime_error("duplicate source " + file);
        }
    }
    return sources;
}

static Scalar unit(const Value& result, const std::string& path) {
    const auto& fields = std::get<Ordered>(result);
    const auto& status = std::get<std::string>(fields.at(0));
    if (status != "Program") {
        const auto line = std::get<Number>(fields.at(1));
        Source{path, static_cast<std::size_t>(line)}.fail("cannot compile this source", status, Phase::reader);
    }
    return sequence::pack(result, {path});
}

Ordered compile(const Program& compiler, const Sources& sources, const std::string& expression) {
    Ordered units;
    for (const auto& [path, source] : sources) {
        units.push_back(unit(compiler.call("ReadUnit", {path, source}), path));
    }
    if (!expression.empty()) {
        units.push_back(unit(compiler.call("CompileExpression", {expression}), "<expression>"));
    }

    auto state = std::get<Ordered>(compiler.call("BeginLink", {units}));
    while (state.at(0) == Scalar{"Linking"}) {
        state = std::get<Ordered>(compiler.call("AdvanceLink", {state}));
    }
    if (state.at(0) == Scalar{"Program"}) return state;

    const auto& code = std::get<std::string>(state.at(0));
    const auto& detail = std::get<std::string>(state.at(1));
    if (state.size() == 2) Source{"<link>"}.fail("duplicate function " + detail, code, Phase::discovery);

    const auto& path = std::get<std::string>(state.at(2));
    const auto line = std::get<Number>(state.at(3));
    const auto& owner = std::get<std::string>(state.at(4));
    Source{path, static_cast<std::size_t>(line)}.fail(owner + " " + detail, code, Phase::discovery);
}

Value run(const Program& compiler, const Sources& sources, const std::string& expression) {
    if (expression.empty() || expression.find_first_of("\r\n") != std::string::npos) {
        throw std::runtime_error("expected a single expression");
    }

    return load(compile(compiler, sources, expression)).call("<expression>", {});
}

} // namespace bootstrap
