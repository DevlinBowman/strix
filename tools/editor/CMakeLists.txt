# Keep the protocol helper headless and independent of the Neovim client.
add_library(strix_editor STATIC
    driver.cpp
    session.cpp
    symbols.cpp
    sources.cpp
    index.cpp
    expressions.cpp
)
target_include_directories(strix_editor PUBLIC "${PROJECT_SOURCE_DIR}/tools")
target_link_libraries(strix_editor PUBLIC strix_host)

add_executable(strix-editor main.cpp)
target_link_libraries(strix-editor PRIVATE strix_editor)

include(GNUInstallDirs)
install(TARGETS strix-editor RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# Navigation should land on the declarations that match this binary, including
# when the installation prefix is chosen after the build or moved later.
set(definitions
    src/language/native.strix
    src/language/values.cpp
    src/language/universe/universe.cpp
    library/standard/library.cpp
)
file(RELATIVE_PATH STRIX_DEFINITIONS_DIR "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_DATADIR}/strix")
set(STRIX_DEFINITION_PATHS "")
foreach(file IN LISTS definitions)
    string(APPEND STRIX_DEFINITION_PATHS "    \"${file}\",\n")
endforeach()
configure_file(definitions.hpp.in "${PROJECT_BINARY_DIR}/generated/editor/definitions.hpp" @ONLY)

# Out-of-tree development builds can jump to original sources. This hint
# stays in the build directory and is never installed or linked into a tool.
file(GENERATE OUTPUT "$<TARGET_FILE_DIR:strix-editor>/strix-editor.source" CONTENT "${PROJECT_SOURCE_DIR}\n")

foreach(file IN LISTS definitions ITEMS strix.workspace universes/strata.strix)
    get_filename_component(directory "${file}" DIRECTORY)
    install(FILES "${PROJECT_SOURCE_DIR}/${file}" DESTINATION "${CMAKE_INSTALL_DATADIR}/strix/${directory}")
endforeach()
