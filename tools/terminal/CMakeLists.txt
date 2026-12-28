# Share text output between the prompt and the browser without pulling in Curses.
add_library(strix_terminal STATIC output.cpp)
target_include_directories(strix_terminal PUBLIC "${PROJECT_SOURCE_DIR}/tools")
target_link_libraries(strix_terminal PUBLIC strix_inspection)
