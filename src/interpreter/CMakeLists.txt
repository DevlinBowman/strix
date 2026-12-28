# Execute expression graphs with a supplied read view, independently of source compilation and live state.
add_library(strix_interpreter STATIC
    applications.cpp
    functions/calls.cpp
    functions/evaluate.cpp
    functions/resolve.cpp
    relations/contracts.cpp
    relations/expressions.cpp
    relations/match.cpp
    relations/projections.cpp
    relations/reader.cpp
    universe.cpp
)
target_link_libraries(strix_interpreter PUBLIC strix_language)
