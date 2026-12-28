# Analyze possible expressions and rule outcomes without accessing live state.
add_library(strix_discovery STATIC
    expressions/bounds.cpp
    expressions/constants.cpp
    expressions/discover.cpp
    rules/consequences.cpp
    rules/impacts.cpp
    rules/lineage.cpp
    rules/partitions.cpp
    rules/relationships.cpp
)
target_link_libraries(strix_discovery PUBLIC strix_language)

# Live traversal and action matching call back into World for concrete checks.
target_sources(strix_runtime PRIVATE
    operations/collect.cpp
    operations/domain.cpp
    operations/match.cpp
    relations/contracts.cpp
    relations/match.cpp
    relations/traversal.cpp
)
