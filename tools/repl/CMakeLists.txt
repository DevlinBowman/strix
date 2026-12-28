# Run the line prompt independently of argument parsing and the full-screen browser.
add_library(strix_repl STATIC
    prompt.cpp
)
target_link_libraries(strix_repl PUBLIC strix_application strix_terminal)
