cmake_minimum_required(VERSION 3.16)
project(
  DSA_CODE
  VERSION 1.0
  LANGUAGES CXX)

add_compile_definitions(_GLIBCXX_PARALLEL)

# Set C++20 as standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# For clangd: also gives new files the right flags in the editor
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Options
option(ENABLE_WARNINGS "Enable compiler warnings" OFF)

# Compiler warnings
if(ENABLE_WARNINGS)
  if(MSVC)
    add_compile_options(/W4 /WX)
  else()
    add_compile_options(-Wall -Wextra -Wpedantic)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
      add_compile_options(-Werror)
    endif()
  endif()
endif()

# --- Dependencies ---
find_package(fmt REQUIRED)
find_package(TBB REQUIRED)
find_package(OpenMP REQUIRED)

# Add header-only utils library
add_subdirectory(lib)

# --- Modules ---
# Every .cpp file in modules/ becomes its own executable. New files are found
# automatically. A module that includes utils/check.hpp checks its own results,
# so it also becomes a test: run them with ctest.
enable_testing()
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/modules/*.cpp)

foreach(source ${SOURCES})
  get_filename_component(module ${source} NAME_WE)
  add_executable(${module} ${source})
  target_link_libraries(${module} PRIVATE utils OpenMP::OpenMP_CXX TBB::tbb)

  file(STRINGS ${source} has_self_check REGEX "^#include [\"<]utils/check\\.hpp")
  if(has_self_check)
    add_test(NAME ${module} COMMAND ${module} --check)
    # One OpenMP thread: _GLIBCXX_PARALLEL would start a full thread team even
    # for tiny arrays. TIMEOUT catches endless loops.
    set_tests_properties(${module} PROPERTIES ENVIRONMENT "OMP_NUM_THREADS=1"
                                              TIMEOUT 60)
  else()
    # Run CMake again when this file changes, in case it gets a self-check
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${source})
  endif()
endforeach()
