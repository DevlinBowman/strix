# Register checks against the smallest component that supplies the exercised behavior.
set(fixtures "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
set(test_root "${CMAKE_CURRENT_SOURCE_DIR}")

function(strix_test name target file libraries)
    add_executable(${target} ${file})
    target_include_directories(${target} PRIVATE "${test_root}" "${fixtures}")
    target_link_libraries(${target} PRIVATE ${libraries})
    add_test(NAME ${name} COMMAND ${target} ${ARGN})
endfunction()

# The practice deck is the only consumer of the optional card adapter here.
add_subdirectory("${PROJECT_SOURCE_DIR}/examples/card_zones" card_zones)
add_library(practice_game STATIC fixtures/decks/setup.cpp)
target_include_directories(practice_game PUBLIC fixtures)
target_link_libraries(practice_game PUBLIC deck_zones)

strix_test(compiler_program compiler_tests compiler/program.cpp strix_compiler "${PROJECT_SOURCE_DIR}")
strix_test(interpreter_evaluation interpreter_tests interpreter/evaluation.cpp strix_interpreter)
strix_test(language language_tests language/catalog.cpp strix_compiler)
strix_test(expressions expression_tests language/expressions.cpp strix_compiler)
strix_test(selfhost_parity selfhost_tests selfhost/parity.cpp "strix_project;strix_compiler" "${PROJECT_SOURCE_DIR}")
strix_test(bounds bounds_tests discovery/bounds.cpp strix_compiler)
strix_test(spacing spacing_tests frontend/spacing.cpp strix_application "${fixtures}")
strix_test(discovery discovery_tests discovery/requirements.cpp "strix_inspection;strix_core" "${fixtures}/discovery")
strix_test(functions function_tests runtime/functions.cpp strix_application "${fixtures}/functions")
strix_test(preview preview_tests runtime/preview.cpp "strix_inspection;strix_core" "${PROJECT_SOURCE_DIR}")
strix_test(world strix_tests runtime/world.cpp "strix_inspection;strix_core" "${PROJECT_SOURCE_DIR}")
strix_test(decks deck_tests runtime/decks.cpp practice_game "${fixtures}/decks" "${PROJECT_SOURCE_DIR}/universes/strata.strix")
strix_test(deck_play deck_play_tests application/deck_play.cpp "practice_game;strix_application" "${PROJECT_SOURCE_DIR}")
strix_test(interpreter_session session_tests application/session.cpp strix_session)
strix_test(project project_tests application/project.cpp "strix_cli;strix_core" "${fixtures}")

add_subdirectory(inspection)
add_subdirectory(integration)

find_package(Python3 3.9 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME publication_checks
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/publication/checks.py")
endif()

find_program(NVIM_EXECUTABLE nvim)
if(NVIM_EXECUTABLE AND EXISTS "${PROJECT_SOURCE_DIR}/nvim")
    add_subdirectory(editor)
endif()
