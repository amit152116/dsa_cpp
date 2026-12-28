cmake_minimum_required(VERSION 3.10)
project(
  DSA_CODE
  VERSION 1.0
  LANGUAGES CXX)

add_compile_definitions(_GLIBCXX_PARALLEL)

# Set C++20 as standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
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

# Modules whose main() checks its own results and returns non-zero on failure.
# Run them with ctest.
enable_testing()
set(SELF_CHECKED_MODULES
    # Array
    KadaneAlgorithm
    SpiralMatrix
    # Backtracking
    N-Queen
    Sudoku
    # Data Structure
    BST
    BinaryTree
    HashMap
    HashTable
    Heap
    LinkedList
    MerkleTree
    MinQueue
    MinStack
    Queue
    Stack
    Trie
    # Dynamic Programming
    CoinChange
    CoinChangeCombination
    HouseRobbery
    MaxSumNonAdjacent
    MinSquares
    RatMaze
    # Graph
    BellmanFord
    DijkstraAlgorithm
    FloydWarshall
    GraphDirect
    GraphUndirected
    KosarajuAlgorithm
    KruskalMST
    PrimsMST
    TarjanAlgorithm
    # Greedy
    ActivitySelection
    FractionalKnapsack
    MaxMinDiff
    OptimalPatternMerge
    # Numbers
    BinaryExponentiation
    CatalanNumbers
    KaratsubaMultiplication
    LongDivision
    LongMultiplication
    PrimalityTest
    ReverseNumber
    # Searching
    BinarySearch
    InfinityBinarySearch
    # Sorting
    BubbleSort
    CountingSort
    GenericIteratorSort
    InsertionBinarySort
    InsertionSort
    MergeSort
    ParallelSort
    QuickSort
    SelectionSort
    # String
    DamerauLevenshteinDistance
    DuplicateString
    EncodingDecoding
    HammingDistance
    LevenshteinDistance
    RabinKarp)

# --- Build each module file as its own executable ---
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/modules/*.cpp)

foreach(source ${SOURCES})
  get_filename_component(EXECUTABLE ${source} NAME_WE)
  add_executable(${EXECUTABLE} ${source})
  target_link_libraries(
    ${EXECUTABLE}
    PRIVATE utils
    PUBLIC OpenMP::OpenMP_CXX TBB::tbb)
endforeach()

foreach(module ${SELF_CHECKED_MODULES})
  add_test(NAME ${module} COMMAND ${module} --check)
  # One OpenMP thread: _GLIBCXX_PARALLEL would start a full thread team even for
  # tiny arrays. TIMEOUT catches endless loops.
  set_tests_properties(${module} PROPERTIES ENVIRONMENT "OMP_NUM_THREADS=1"
                                            TIMEOUT 60)
endforeach()
