# Exercise the browser through a test buffer without opening a terminal.
function(inspection_test suite)
    strix_test(inspection_${suite} inspection_${suite} ${suite}.cpp "strix_inspector;${ARGN}" "${PROJECT_SOURCE_DIR}")
endfunction()

foreach(suite IN ITEMS
    help context description notation diagnostics invariants mutations positions
    combine standard library print annotations ordered records capture
    relations relationships relationship_discovery filters browser navigation
    folds syntax changes initial lineage operations inputs input_log completion ranges subjects iteration)
    inspection_test(${suite})
endforeach()

inspection_test(collections practice_game)
