# Assemble projects independently of session state and the selected host.
add_library(strix_project STATIC
    project/discovery.cpp
    project/project.cpp
    project/workspace.cpp
)
target_link_libraries(strix_project PUBLIC strix_language)

# Evaluate submitted source without installing the prompt or its display conventions.
add_library(strix_session STATIC
    session/inspect.cpp
    session/output.cpp
    session/session.cpp
)
target_link_libraries(strix_session PUBLIC strix_core strix_inspection)

add_library(strix_application STATIC
    completion/help.cpp
    completion/operations.cpp
    completion/options.cpp
    completion/values.cpp
    help/catalog.cpp
    help/lookup.cpp
    help/world.cpp
    session/commands.cpp
    session/log.cpp
    session/print.cpp
    session/subjects.cpp
)
target_link_libraries(strix_application PUBLIC strix_project strix_session)
