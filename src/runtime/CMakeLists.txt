# Manage live state, concrete checks and publication. Inline requests use the expression compiler.
target_sources(strix_runtime PRIVATE
    addresses.cpp
    evaluation.cpp
    extension.cpp
    invariants.cpp
    opening.cpp
    operations/application.cpp
    operations/evidence.cpp
    perform.cpp
    preview.cpp
    relations/questions.cpp
    relationships.cpp
    selection/actions.cpp
    selection/predicates.cpp
    selection/relationships.cpp
    selection/selection.cpp
    subjects/actions.cpp
    subjects/applications.cpp
    subjects/bindings.cpp
    subjects/composition.cpp
    subjects/evaluation.cpp
    subjects/invoke.cpp
    subjects/populations.cpp
    subjects/predicates.cpp
    subjects/projections.cpp
    subjects/sequences.cpp
    world.cpp
    zones/collections.cpp
)
target_link_libraries(strix_runtime PUBLIC strix_interpreter strix_discovery PRIVATE strix_expression_compiler)

if(STRIX_EXPERIMENTAL_CORE)
    target_sources(strix_runtime PRIVATE operations/sequence.cpp)
endif()
