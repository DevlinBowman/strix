# Build the standalone Strix tools for distribution, even when reusing a development cache.
set(CMAKE_BUILD_TYPE Release CACHE STRING "Build configuration" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "Build tests" FORCE)
