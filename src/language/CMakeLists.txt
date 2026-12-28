# Provide the semantic model, type and value operations shared by the compiler and interpreter.
target_sources(strix_language PRIVATE
    applications/value.cpp
    catalog.cpp
    diagnostics/diagnostic.cpp
    diagnostics/format.cpp
    diagnostics/symbols.cpp
    functions/operations.cpp
    ordered.cpp
    ranges/range.cpp
    references.cpp
    relations/realize.cpp
    rules/selection.cpp
    sequences/access.cpp
    sequences/combine.cpp
    symbols.cpp
    universe/collections.cpp
    universe/universe.cpp
    values.cpp
)
