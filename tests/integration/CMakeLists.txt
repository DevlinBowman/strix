# Check agreement across linking, discovery, inspection and execution using the same authored inputs.
function(semantics_test name file)
    strix_test(semantics_${name} semantics_${name} ${file} "${ARGN}" "${PROJECT_SOURCE_DIR}")
endfunction()

semantics_test(answers answers.cpp strix_core)
semantics_test(relations relations.cpp strix_core)
semantics_test(evidence operations/evidence.cpp strix_core)
semantics_test(authored operations/authored.cpp strix_session)
semantics_test(linked bootstrap/linked.cpp strix_compiler)
semantics_test(fields bootstrap/fields.cpp strix_session)
semantics_test(policies bootstrap/policies.cpp strix_session)
semantics_test(registry bootstrap/registry.cpp strix_session)

if(STRIX_EXPERIMENTAL_CORE)
    semantics_test(sequence operations/sequence.cpp strix_core)
endif()

foreach(suite IN ITEMS parity source clauses roles membership branches states dynamic properties collections transfer pulse duel)
    strix_test(strata_${suite} strata_${suite} strata/${suite}.cpp strix_application "${PROJECT_SOURCE_DIR}")
endforeach()
strix_test(strata_evidence strata_evidence strata/evidence.cpp "strix_cli;strix_application" "${PROJECT_SOURCE_DIR}")

add_test(NAME repl_session COMMAND ${CMAKE_COMMAND}
    -Droot=${PROJECT_SOURCE_DIR}
    -Dprogram=$<TARGET_FILE:strix>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/repl.cmake)

add_test(NAME project_discovery COMMAND ${CMAKE_COMMAND}
    -Dprogram=$<TARGET_FILE:strix>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/projects.cmake)
