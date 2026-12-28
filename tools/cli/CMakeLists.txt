# Select a program from arguments before connecting the chosen interface to the host.
add_library(strix_cli STATIC load.cpp)
target_include_directories(strix_cli PUBLIC "${PROJECT_SOURCE_DIR}/tools")
target_link_libraries(strix_cli PUBLIC strix_project strix_compiler)

add_library(strix_console STATIC terminal.cpp)
target_link_libraries(strix_console PUBLIC strix_host strix_repl strix_inspector)

add_executable(strix main.cpp)
target_link_libraries(strix PRIVATE strix_cli strix_console)

include(GNUInstallDirs)
install(TARGETS strix RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
