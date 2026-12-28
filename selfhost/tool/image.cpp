// Restore the build's immutable cells to Strix rows. The normal graph loader
// then handles both the embedded compiler and the programs it compiles.
#include "image.hpp"

#include "language/sequences/combine.hpp"

#include <iterator>

namespace bootstrap {
using namespace strix;
namespace {

struct Cell {
    enum Kind { row, text, integer, boolean } kind;
    Number value;
    const char* bytes = nullptr;
};

#ifndef STRIX_SEED_IMAGE
#define STRIX_SEED_IMAGE "compiler.inc"
#endif

constexpr Cell image[] = {
#include STRIX_SEED_IMAGE
};

Value readValue(std::size_t& position) {
    if (position >= std::size(image)) throw std::runtime_error("incomplete compiler image");

    const auto& cell = image[position++];
    switch (cell.kind) {
    case Cell::text:
        return Scalar{std::string(cell.bytes, cell.value)};
    case Cell::integer:
        return Scalar{cell.value};
    case Cell::boolean:
        return Scalar{cell.value != 0};
    case Cell::row:
        Ordered items;
        items.reserve(cell.value);
        for (Number i = 0; i < cell.value; ++i) {
            items.push_back(sequence::pack(readValue(position), {}));
        }
        return items;
    }
    throw std::runtime_error("invalid compiler image");
}

} // namespace

Ordered compilerGraph() {
    std::size_t position = 0;
    auto value = readValue(position);
    if (!std::holds_alternative<Ordered>(value)) throw std::runtime_error("expected a typed compiler image");

    if (position != std::size(image)) throw std::runtime_error("trailing compiler data");
    return std::get<Ordered>(std::move(value));
}

Program buildFromImage(const Ordered& embedded, const Sources& sources, bool verifyRebuild) {
    const auto compiler = load(embedded);
    const auto graph = compile(compiler, sources);
    if (verifyRebuild && !(embedded == graph)) throw std::runtime_error("linked compiler changed on rebuild");

    return load(graph);
}

} // namespace bootstrap
