# Only the interactive browser needs the optional terminal library.
add_library(strix_inspector STATIC
    folds.cpp
    hints.cpp
    keys.cpp
    model.cpp
    navigation.cpp
    notation.cpp
    prompt.cpp
    syntax.cpp
    terminal.cpp
    text.cpp
    view.cpp
)
target_link_libraries(strix_inspector PUBLIC strix_application strix_terminal)

if(UNIX)
    if(NOT APPLE)
        set(CURSES_NEED_WIDE TRUE)
    endif()
    find_package(Curses QUIET)
    if(CURSES_FOUND)
        target_compile_definitions(strix_inspector PRIVATE STRIX_CURSES)
        target_include_directories(strix_inspector PRIVATE ${CURSES_INCLUDE_DIRS})
        target_link_libraries(strix_inspector PRIVATE ${CURSES_LIBRARIES})
    endif()
endif()
