# Header-only library
add_library(utils INTERFACE)
target_include_directories(utils INTERFACE include)
target_link_libraries(utils INTERFACE fmt::fmt-header-only)

# Optional alias
add_library(concepts::utils ALIAS utils)
