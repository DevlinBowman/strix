# Verify the prompt and non-interactive browser share action history and live state.
execute_process(
    COMMAND "${program}" tests/fixtures/duel
    WORKING_DIRECTORY "${root}"
    INPUT_FILE "${CMAKE_CURRENT_LIST_DIR}/repl.txt"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
)

if(NOT status EQUAL 0)
    message(FATAL_ERROR "Prompt session failed\n${error}")
endif()

string(REPLACE "\r\n" "\n" output "${output}")
string(FIND "${output}" "Strix | :help for commands | quit to exit\n> " start)
if(NOT start EQUAL 0)
    message(FATAL_ERROR "Expected a single hint before the first prompt\n${output}")
endif()

if(NOT output MATCHES "Input log \\(1\\)\n +1 +Hit Ada\n> 1 +Hit Ada\n> +@Ada[.]Life : 5(\n|$)")
    message(FATAL_ERROR "Expected one shared action and the updated Life value\n${output}")
endif()
