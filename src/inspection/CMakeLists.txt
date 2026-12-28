# Render declarations and recorded evidence without starting a session or a terminal.
add_library(strix_inspection STATIC
    annotations.cpp
    catalog.cpp
    context.cpp
    description/declarations.cpp
    description/describe.cpp
    description/expressions.cpp
    description/fragments.cpp
    description/functions.cpp
    description/names.cpp
    description/notation.cpp
    description/questions.cpp
    description/rules.cpp
    description/source.cpp
    description/subjects.cpp
    description/vocabulary.cpp
    manual/chapters.cpp
    outline.cpp
    relations.cpp
    reports/addresses.cpp
    reports/collections.cpp
    reports/context.cpp
    reports/discovery.cpp
    reports/evidence.cpp
    reports/functions.cpp
    reports/inspect.cpp
    reports/instances.cpp
    reports/live.cpp
    reports/perform.cpp
    reports/preview.cpp
    reports/relationships.cpp
    reports/requirements.cpp
    reports/source.cpp
    reports/trace.cpp
    tags.cpp
)
target_link_libraries(strix_inspection PUBLIC strix_runtime PRIVATE strix_expression_compiler)
