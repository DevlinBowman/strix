// Compile the Strix compiler at build time. The generated table holds only
// immutable graph data, so starting the tool never has to parse the compiler.
#include "image.hpp"

#include "application/project/project.hpp"

#include <fstream>
#include <iostream>

namespace {
using namespace strix;

void writeText(std::ostream& out, const std::string& text) {
    constexpr char hex[] = "0123456789abcdef";
    out << "{Cell::text, " << text.size() << ", \"";
    for (const unsigned char byte : text) {
        out << "\\x" << hex[byte >> 4] << hex[byte & 15];
    }
    out << "\"},\n";
}

void writeRow(std::ostream& out, const Ordered& row) {
    out << "{Cell::row, " << row.size() << "},\n";
    for (const auto& item : row) {
        if (const auto* child = std::get_if<Nested>(&item)) {
            writeRow(out, child->data->items);
        } else if (const auto* text = std::get_if<std::string>(&item)) {
            writeText(out, *text);
        } else if (const auto* number = std::get_if<Number>(&item)) {
            out << "{Cell::integer, " << *number << "},\n";
        } else if (const auto* flag = std::get_if<bool>(&item)) {
            out << "{Cell::boolean, " << *flag << "},\n";
        } else {
            throw std::runtime_error("unexpected value in a compiler graph");
        }
    }
}

void generate(const std::string& output) {
    const auto project = readProject(STRIX_SELFHOST_DIR);
#ifdef STRIX_SEED_IMAGE
    const auto seed = bootstrap::load(bootstrap::compilerGraph());
#else
    const auto seed = bootstrap::native(project.world);
#endif
    const auto graph = bootstrap::compile(seed, bootstrap::readSources(project.world));
    bootstrap::load(graph);

    std::ofstream out(output);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << "// Generated from the Strix compiler modules by strix-seed.\n";
    writeRow(out, graph);
    out.close();
}

} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("expected an output file for the compiler graphs");
        generate(argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << strix::report(error) << '\n';
        return 1;
    }
}
