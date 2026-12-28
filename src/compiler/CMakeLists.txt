# The compiler and live queries use one binder for function bodies and inline expressions.
add_library(strix_expression_compiler STATIC
    expressions/bindings.cpp
    expressions/infer.cpp
    expressions/inline.cpp
    expressions/steps.cpp
)
target_link_libraries(strix_expression_compiler PUBLIC strix_discovery)

# The Universe linker evaluates authored policy classifiers without creating a World.
add_library(strix_compiler STATIC
    compile.cpp
    declarations/catalog.cpp
    declarations/collect.cpp
    declarations/link.cpp
    declarations/openings.cpp
    declarations/relationships.cpp
    rules/branches.cpp
    rules/mutations.cpp
    rules/parameters.cpp
    rules/relationships.cpp
    rules/requirements.cpp
    universe/collections.cpp
    universe/link.cpp
    universe/policies.cpp
)
target_link_libraries(strix_compiler PUBLIC strix_expression_compiler strix_interpreter)
