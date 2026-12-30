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
  # file.cpp is in tests/compile_errors/. The test uses the include folders of
  # the target, also those of fmt.
  function(add_compile_test target file case message)
    set(folders $<TARGET_PROPERTY:${target},INCLUDE_DIRECTORIES>)
    add_test(
      NAME ${target}.${case}
      COMMAND
        ${CMAKE_CXX_COMPILER} -std=c++20 -fsyntax-only
        "$<$<BOOL:${folders}>:-I$<JOIN:${folders},;-I>>" -D${case}
        ${PROJECT_SOURCE_DIR}/tests/compile_errors/${file}
      COMMAND_EXPAND_LISTS)
    # English messages
    set_tests_properties(${target}.${case} PROPERTIES ENVIRONMENT LC_ALL=C)
    if(message)
      set_tests_properties(${target}.${case} PROPERTIES PASS_REGULAR_EXPRESSION
                                                        "${message}")
    endif()
  endfunction()

  add_compile_test(MemoryMapTest MemoryMap.cpp VALID "")
  add_compile_test(MemoryMapTest MemoryMap.cpp TOO_MANY_FIELDS
                   "FIELDS takes 1 to 16 fields")
  add_compile_test(MemoryMapTest MemoryMap.cpp NO_FIELDS
                   "FIELDS takes 1 to 16 fields")
  add_compile_test(MemoryMapTest MemoryMap.cpp BIT_FIELD "bit-?field")
  add_compile_test(MemoryMapTest MemoryMap.cpp PRIVATE_MEMBER
                   "is (a )?private")

  add_compile_test(BenchmarkTest Benchmark.cpp VALID "")
  add_compile_test(BenchmarkTest Benchmark.cpp BUILD_WITHOUT_RESULT
                   "Benchmark: with a build function, write Benchmark<Input, Result>")
  add_compile_test(BenchmarkTest Benchmark.cpp WRONG_FUNCTION
                   "Benchmark: the function must take a const Input&")
  add_compile_test(BenchmarkTest Benchmark.cpp BY_VALUE
                   "Benchmark: the function must take an Input& and change it")
  add_compile_test(BenchmarkTest Benchmark.cpp OTHER_RESULT
                   "Benchmark: the function must return a Result")
  add_compile_test(BenchmarkTest Benchmark.cpp CUT_RESULT
                   "Benchmark: the function must return a Result")
  add_compile_test(BenchmarkTest Benchmark.cpp NO_RESULT
                   "Benchmark: the function must return a Result")
  add_compile_test(BenchmarkTest Benchmark.cpp WITHOUT_INPUT
                   "Benchmark: the function must take what was built")
endif()
