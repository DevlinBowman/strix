// Compile additions against the current Universe and let the World validate the replacement atomically.
#include "compiler/compile.hpp"
#include "runtime/world.hpp"

#include <utility>

namespace strix {

void World::extend(Document additions) {
    auto source = extensionSource(std::move(additions));
    auto program = compile(std::move(source), book->universe, book->bindingNotes);

    install(std::move(program));
}

} // namespace strix
