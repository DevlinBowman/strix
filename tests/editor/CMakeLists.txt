# Check the local Neovim client against the helper built in this configuration.
set(suites format describe highlighting projects navigation assistance query)

foreach(suite IN LISTS suites)
    add_test(NAME strix_nvim_${suite} COMMAND ${NVIM_EXECUTABLE} --headless -u NONE -i NONE -n
        -l ${CMAKE_CURRENT_SOURCE_DIR}/${suite}.lua
        ${PROJECT_SOURCE_DIR} $<TARGET_FILE:strix-editor>)
endforeach()
