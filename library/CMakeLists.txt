# Register the standard library once for the reader, evaluator and tools.
target_sources(strix_language PRIVATE
    standard/collections.cpp
    standard/conversion.cpp
    standard/library.cpp
    standard/math.cpp
    standard/modules.cpp
    standard/patterns.cpp
    standard/strings.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(RE2 REQUIRED IMPORTED_TARGET re2)
pkg_check_modules(UTF8PROC REQUIRED IMPORTED_TARGET libutf8proc)
target_link_libraries(strix_language PRIVATE PkgConfig::RE2 PkgConfig::UTF8PROC)
