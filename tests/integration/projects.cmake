# Exercise discovery through the actual command, including launches from a
# subdirectory, independent workspaces and explicit source overrides.
set(base "${CMAKE_CURRENT_BINARY_DIR}/project detection")
set(game "${base}/game")
set(work "${base}/workspace")
file(MAKE_DIRECTORY "${game}/pieces" "${game}/.hidden" "${game}/nested" "${work}/first")
file(WRITE "${base}/input" "@Ada.Life\nquit\n")

function(invoke status expected)
    execute_process(
        COMMAND "${program}" ${ARGN}
        WORKING_DIRECTORY "${cwd}"
        INPUT_FILE "${base}/input"
        RESULT_VARIABLE code
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )
    if(NOT code EQUAL status OR NOT "${output}${error}" MATCHES "${expected}")
        message(FATAL_ERROR "strix ${ARGN} in ${cwd} returned ${code}, expected ${expected}\n${output}${error}")
    endif()
    set(report "${output}" PARENT_SCOPE)
endfunction()

set(model ":: Player _\n    Life : ^Integer\n")
set(player "; Ada ^Player\n    Life : 10\n")
file(WRITE "${game}/strix.project" ":: Game ^Project\n    Universe : \"rules.strix\"\n")
file(WRITE "${game}/rules.strix" ":: Active _\n    is : ^Selector\n    where : ^Predicate\n")
file(WRITE "${game}/model.strix" "${model}")
file(WRITE "${game}/pieces/player.strix" "${player}")
file(WRITE "${game}/.hidden/junk.strix" "invalid")
file(WRITE "${game}/nested/strix.project" ":: Nested ^Project\n")
file(WRITE "${game}/nested/other.strix" "${model}${player}")

set(cwd "${game}/pieces")
invoke(0 "@Ada.Life : 10")
invoke(0 "Project +Game" --show-project)
if(NOT report MATCHES "Universe +[^\n]*rules.strix" OR NOT report MATCHES "Source +[^\n]*player.strix"
    OR report MATCHES "junk.strix|other.strix|Source +[^\n]*rules.strix")
    message(FATAL_ERROR "Incorrect membership\n${report}")
endif()

set(cwd "${base}")
foreach(path IN ITEMS game game/strix.project game/pieces game/pieces/player.strix game/rules.strix)
    invoke(0 "@Ada.Life : 10" "${path}")
endforeach()
invoke(0 "Project +Nested" --show-project game/nested/other.strix)
invoke(1 "cannot open" --show-project game/missing.strix)
invoke(1 "expected strix --show-project" --show-project game game/pieces)

# Inspecting the boundary never executes its World. Explicit lists still
# work when a sibling file would prevent the whole project from compiling.
file(WRITE "${game}/broken.strix" ":: Broken ^\n")
invoke(0 "broken.strix" --show-project game/model.strix)
invoke(1 "broken.strix" game/model.strix)
invoke(0 "Strix" --no-universe game/model.strix)
invoke(0 "@Ada.Life : 10" game/model.strix game/pieces/player.strix)
invoke(0 "@Ada.Life : 10" --universe game/rules.strix game/model.strix game/pieces/player.strix)
file(REMOVE "${game}/broken.strix")

file(WRITE "${work}/first/model.strix" "${model}")
file(WRITE "${work}/one.strix" "${player}")
file(WRITE "${work}/two.strix" "${model}; Ada ^Player\n    Life : 25\n")
file(WRITE "${work}/extra.strix" "${model}${player}")
file(WRITE "${work}/strix.workspace" [=[
:: First ^Project
    Universe : "../game/rules.strix"
    Source : "first/model.strix"
    Source : "one.strix"
]=])
invoke(0 "@Ada.Life : 10" workspace/strix.workspace)
file(APPEND "${work}/strix.workspace" ":: Second ^Project\n    Source : \"two.strix\"\n")
invoke(0 "Project +First" --show-project workspace/first)
invoke(0 "@Ada.Life : 10" workspace/one.strix)
invoke(0 "@Ada.Life : 25" workspace/two.strix)
invoke(0 "standalone" --show-project workspace/extra.strix)
invoke(1 "multiple projects.*choose a Source file" workspace)
invoke(1 "multiple projects.*choose a Source file" --show-project workspace/strix.workspace)
file(APPEND "${work}/strix.workspace" "    Source : \"./one.strix\"\n")
invoke(1 "multiple projects for" workspace/one.strix)

# A Universe can be developed on its own, as with the installed native
# declarations. Each file must see the rest of the group.
set(contracts "${base}/contracts")
file(MAKE_DIRECTORY "${contracts}/shared")
file(WRITE "${contracts}/shared/base.strix" ":: Base _\n")
file(WRITE "${contracts}/rules.strix" ":: Derived ^Base\n")
file(WRITE "${contracts}/strix.workspace" [=[
:: Contracts ^Project
    Universe : "shared/base.strix"
    Universe : "rules.strix"
]=])

foreach(path IN ITEMS contracts contracts/strix.workspace contracts/shared
                      contracts/shared/base.strix contracts/rules.strix)
    invoke(0 "Project +Contracts" --show-project "${path}")
    if(NOT report MATCHES "Universe +[^\n]*base.strix"
       OR NOT report MATCHES "Universe +[^\n]*rules.strix" OR report MATCHES "Source +")
        message(FATAL_ERROR "Incorrect Universe group\n${report}")
    endif()
endforeach()
