# Embed documents with repository-relative names. Only the build system needs a
# checkout path, so binaries and diagnostic origins survive moving the install.
function(strix_document name relative)
    set(path "${PROJECT_SOURCE_DIR}/${relative}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    file(READ "${path}" contents)
    set(${name}_FILE "${relative}" PARENT_SCOPE)
    set(${name}_SOURCE "${contents}" PARENT_SCOPE)
endfunction()

strix_document(STRIX_NATIVE src/language/native.strix)
strix_document(STRIX_DIAGNOSTIC src/language/diagnostics/definitions.strix)
configure_file(src/language/native.hpp.in generated/language/native.hpp @ONLY)

strix_document(STRATA_POLICY src/language/universe/policies.strix)
configure_file(src/language/universe/source.hpp.in generated/language/universe/source.hpp @ONLY)

# Keep each reading document separate so diagnostics retain the authored file and line.
set(STRIX_READING_SOURCES "")
foreach(name IN ITEMS symbols declarations bindings functions expressions collections relationships projections applications notation scope)
    strix_document(reading "src/inspection/readings/${name}.strix")
    string(APPEND STRIX_READING_SOURCES "    {R\"strix(${reading_FILE})strix\", R\"strix(${reading_SOURCE})strix\"},\n")
endforeach()
configure_file(src/inspection/readings/sources.hpp.in generated/inspection/readings/sources.hpp @ONLY)

foreach(guide IN ITEMS manual syntax library)
    strix_document(guide_text "docs/${guide}.md")
    set(STRIX_GUIDE_${guide} "${guide_text_SOURCE}")
endforeach()
configure_file(src/inspection/manual/guides.hpp.in generated/inspection/manual/guides.hpp @ONLY)
