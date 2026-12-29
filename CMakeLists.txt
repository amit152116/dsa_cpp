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
# so it also becomes a test: run them with ctest. The files in tests/ test the
# library in lib/ and work the same way.
enable_testing()
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/modules/*.cpp
     ${PROJECT_SOURCE_DIR}/tests/*.cpp)
list(FILTER SOURCES EXCLUDE REGEX "/tests/compile_errors/")

foreach(source ${SOURCES})
  get_filename_component(module ${source} NAME_WE)
  add_executable(${module} ${source})
  target_link_libraries(${module} PRIVATE utils OpenMP::OpenMP_CXX TBB::tbb)

  file(STRINGS ${source} has_self_check REGEX "^#include [\"<]utils/check\\.hpp")
  if(has_self_check)
    add_test(NAME ${module} COMMAND ${module} --check)
    # TIMEOUT catches endless loops
    set_tests_properties(${module} PROPERTIES TIMEOUT 60)
  else()
    # Run CMake again when this file changes, in case it gets a self-check
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${source})
  endif()
endforeach()

# --- Compile errors ---
# Uses of the library that must not compile, each with its own message. Such a
# test only runs the compiler. VALID must compile.
if(NOT MSVC)
  # The same include folders as the test program, also those of fmt
  set(folders $<TARGET_PROPERTY:MemoryMapTest,INCLUDE_DIRECTORIES>)

  function(add_compile_test case message)
    add_test(
      NAME MemoryMapTest.${case}
      COMMAND
        ${CMAKE_CXX_COMPILER} -std=c++20 -fsyntax-only
        "$<$<BOOL:${folders}>:-I$<JOIN:${folders},;-I>>" -D${case}
        ${PROJECT_SOURCE_DIR}/tests/compile_errors/MemoryMap.cpp
      COMMAND_EXPAND_LISTS)
    # English messages
    set_tests_properties(MemoryMapTest.${case} PROPERTIES ENVIRONMENT LC_ALL=C)
    if(message)
      set_tests_properties(MemoryMapTest.${case}
                           PROPERTIES PASS_REGULAR_EXPRESSION "${message}")
    endif()
  endfunction()

  add_compile_test(VALID "")
  add_compile_test(TOO_MANY_FIELDS "FIELDS takes 1 to 16 fields")
  add_compile_test(NO_FIELDS "FIELDS takes 1 to 16 fields")
  add_compile_test(BIT_FIELD "bit-?field")
  add_compile_test(PRIVATE_MEMBER "is (a )?private")
endif()
