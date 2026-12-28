# Offer the card zone adapter to applications and the practice fixture.
add_library(deck_zones STATIC zones.cpp)
target_include_directories(deck_zones PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(deck_zones PUBLIC strix_core)
