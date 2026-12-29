# DSA_code

Algorithms, data structures and programming experiments in C++20, written for learning. Every `.cpp` file under `modules/` is a small standalone program.

There are 79 implemented modules and 20 planned ones. Planned modules are files without an implementation yet.

## Build and run

You need CMake, a C++20 compiler with OpenMP, `fmt` and TBB. On Ubuntu:

```bash
sudo apt install cmake g++ libfmt-dev libtbb-dev
```

`./r` finds a program by name, builds it and runs it:

```bash
./r mergesort    # upper or lower case, part of a name is enough
./r              # choose from a list
./r -t mergesort # run its self-check, or all of them without a name
./r -w mergesort # run again after every change
./r -f mergesort # optimized build, for timing
./r -s mergesort # with sanitizers, to find memory bugs
./r -n Graph/MyAlgorithm # create a new module
```

To use CMake directly, the target name is the file name without its extension:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target MergeSort
./build/bin/MergeSort
```

Use `-DCMAKE_BUILD_TYPE=Release` for timing. To build everything, run `cmake --build build -j8`.

## Run the checks

Most programs check their own results. Build everything, then run them all:

```bash
cmake --build build -j8
ctest --test-dir build
```

## Add a module

Run `./r -n <Topic>/<Name>`, or create `modules/<Topic>/<Name>.cpp` with its own `main`. For an empty planned module, `./r -n <Name>` is enough. Every module has the same layout: a header comment with the idea and the complexity, the algorithm, `self_check()`, `demo()` and `main()`. CMake picks it up without any edits. The file name must be unique across all topics because it becomes the target name.

If the program includes `utils/check.hpp`, `ctest` runs it too.

`lib/` holds shared helpers for logging, benchmarking and random input. Format code with `clang-format`.

## Modules

Complexities describe the algorithm. Some functions take containers by value, which adds copying on top.

### Array

| Module | What it covers | Time | Space |
|---|---|---|---|
| [KadaneAlgorithm](<modules/Array/KadaneAlgorithm.cpp>) | Kadane, linear and circular | O(n) | O(1) |
| [SpiralMatrix](<modules/Array/SpiralMatrix.cpp>) | Spiral matrix traversal | O(n * m) | O(1) |

Planned: [RotateMatrix](<modules/Array/RotateMatrix.cpp>)

### Backtracking

| Module | What it covers | Time | Space |
|---|---|---|---|
| [NQueen](<modules/Backtracking/NQueen.cpp>) | N-Queens | O(n!) | O(n^2) |
| [Sudoku](<modules/Backtracking/Sudoku.cpp>) | Sudoku solver | O(9^k), k empty cells | O(k) |

### BitManipulation

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BitManipulation](<modules/BitManipulation/BitManipulation.cpp>) | Power of two, all subsets, single number among triples | O(n * 2^n) for subsets | O(1) |
| [DiffOneDigit](<modules/BitManipulation/DiffOneDigit.cpp>) | Highest and lowest set bit | O(1) | O(1) |

### Cryptography

| Module | What it covers | Time | Space |
|---|---|---|---|
| [RSAEncryption](<modules/Cryptography/RSAEncryption.cpp>) | RSA key generation from small primes | - | - |
| [RSAMessageEncryption](<modules/Cryptography/RSAMessageEncryption.cpp>) | RSA on text with string arithmetic | - | - |

### DataStructures

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BinaryTree](<modules/DataStructures/BinaryTree.cpp>) | Traversals, views, LCA, diameter, flatten | O(n) per operation | O(n) |
| [BST](<modules/DataStructures/BST.cpp>) | Insert, search, delete, build, validate | O(h) per operation, h = height | O(h) |
| [DisjointSet](<modules/DataStructures/DisjointSet.hpp>) | Union by size with path compression | O(α(n)) amortized | O(n) |
| [HashMap](<modules/DataStructures/HashMap.cpp>) | Separate chaining, key to value | O(1) average, O(n) worst | O(n) |
| [HashTable](<modules/DataStructures/HashTable.cpp>) | Separate chaining, set of values | O(1) average, O(n) worst | O(n) |
| [Heap](<modules/DataStructures/Heap.cpp>) | Min heap | O(log n) push and pop, O(1) top | O(n) |
| [LinkedList](<modules/DataStructures/LinkedList.cpp>) | Reverse, merge, cycle, intersection, merge sort | O(n), sort O(n log n) | O(1), sort O(log n) |
| [MerkleTree](<modules/DataStructures/MerkleTree.cpp>) | Hash tree node | O(1) per node | O(n) |
| [MinQueue](<modules/DataStructures/MinQueue.cpp>) | Queue with minimum, three versions | O(1) amortized | O(n) |
| [MinStack](<modules/DataStructures/MinStack.cpp>) | Stack with minimum | O(1) | O(n) |
| [Queue](<modules/DataStructures/Queue.cpp>) | Linked list queue | O(1) | O(n) |
| [Stack](<modules/DataStructures/Stack.cpp>) | Linked list stack | O(1) | O(n) |
| [Trie](<modules/DataStructures/Trie.cpp>) | Insert, search, delete | O(L), word length | O(total characters) |

Planned: [CircularDeque](<modules/DataStructures/CircularDeque.cpp>), [SkipList](<modules/DataStructures/SkipList.cpp>), [SparseTable](<modules/DataStructures/SparseTable.cpp>)

### Design

| Module | What it covers | Time | Space |
|---|---|---|---|
| [LRUCache](<modules/Design/LRUCache.cpp>) | Least recently used cache | O(1) | O(capacity) |
| [Twitter](<modules/Design/Twitter.cpp>) | Tweet feed with follow and unfollow | O(t) per feed, t = tweets | O(t) |

Planned: [LFUCache](<modules/Design/LFUCache.cpp>)

### DynamicProgramming

| Module | What it covers | Time | Space |
|---|---|---|---|
| [CoinChange](<modules/DynamicProgramming/CoinChange.cpp>) | Fewest coins | O(sum * coins) | O(sum) |
| [CoinChangeCombination](<modules/DynamicProgramming/CoinChangeCombination.cpp>) | Count ordered ways to make a sum | O(sum * coins) | O(sum) |
| [HouseRobbery](<modules/DynamicProgramming/HouseRobbery.cpp>) | House robber on a circle | O(n) | O(n) |
| [MaxSumNonAdjacent](<modules/DynamicProgramming/MaxSumNonAdjacent.cpp>) | Recursion, memoization, tabulation | O(n) for the best version | O(n) |
| [MinSquares](<modules/DynamicProgramming/MinSquares.cpp>) | Fewest squares that sum to n | O(n * sqrt(n)) | O(n) |
| [RatMaze](<modules/DynamicProgramming/RatMaze.cpp>) | Count grid paths | O(n * m) | O(n * m) |

Planned: [ClimbingStairs](<modules/DynamicProgramming/ClimbingStairs.cpp>)

### Graph

| Module | What it covers | Time | Space |
|---|---|---|---|
| [AdjacencyMatrix](<modules/Graph/AdjacencyMatrix.cpp>) | Graph as a matrix | O(V^2 + E) to build | O(V^2) |
| [BellmanFord](<modules/Graph/BellmanFord.cpp>) | Shortest paths, negative edges | O(V * E) | O(V) |
| [BipartiteGraph](<modules/Graph/BipartiteGraph.cpp>) | Two-color check | O(V + E) | O(V) |
| [BreadthFirstSearch](<modules/Graph/BreadthFirstSearch.cpp>) | Level by level traversal | O(V + E) | O(V) |
| [ConnectedComponents](<modules/Graph/ConnectedComponents.cpp>) | Component sizes | O(V + E) | O(V) |
| [CycleDetection](<modules/Graph/CycleDetection.cpp>) | Directed, undirected, with disjoint sets | O(V + E) | O(V) |
| [DepthFirstSearch](<modules/Graph/DepthFirstSearch.cpp>) | Recursive and with a stack | O(V + E) | O(V) |
| [DijkstraAlgorithm](<modules/Graph/DijkstraAlgorithm.cpp>) | Shortest paths | O((V + E) log V) | O(V) |
| [FloydWarshall](<modules/Graph/FloydWarshall.cpp>) | All-pairs shortest paths | O(V^3) | O(V^2) |
| [KosarajuAlgorithm](<modules/Graph/KosarajuAlgorithm.cpp>) | Strongly connected components | O(V + E) | O(V + E) |
| [KruskalMST](<modules/Graph/KruskalMST.cpp>) | Minimum spanning tree | O(E log V) | O(V) |
| [PrimsMST](<modules/Graph/PrimsMST.cpp>) | Minimum spanning tree | O(E log V) | O(V) |
| [TarjanAlgorithm](<modules/Graph/TarjanAlgorithm.cpp>) | Strongly connected components | O(V + E) | O(V) |
| [TopologicalSort](<modules/Graph/TopologicalSort.cpp>) | DFS and Kahn's algorithm | O(V + E) | O(V) |

Planned: [AStarAlgorithm](<modules/Graph/AStarAlgorithm.cpp>), [BoruvkaAlgorithm](<modules/Graph/BoruvkaAlgorithm.cpp>), [DinicAlgorithm](<modules/Graph/DinicAlgorithm.cpp>), [EdmondsKarp](<modules/Graph/EdmondsKarp.cpp>), [EulerianPath](<modules/Graph/EulerianPath.cpp>), [FordFulkerson](<modules/Graph/FordFulkerson.cpp>), [GraphCenter](<modules/Graph/GraphCenter.cpp>), [JohnsonAlgorithm](<modules/Graph/JohnsonAlgorithm.cpp>), [TravellingSalesman](<modules/Graph/TravellingSalesman.cpp>)

### Greedy

| Module | What it covers | Time | Space |
|---|---|---|---|
| [ActivitySelection](<modules/Greedy/ActivitySelection.cpp>) | Most non-overlapping activities | O(n log n) | O(n) |
| [FractionalKnapsack](<modules/Greedy/FractionalKnapsack.cpp>) | Best value by ratio | O(n log n) | O(n) |
| [MaxMinDiff](<modules/Greedy/MaxMinDiff.cpp>) | Largest and smallest pair difference sums | O(n log n) | O(log n) |
| [OptimalPatternMerge](<modules/Greedy/OptimalPatternMerge.cpp>) | Cheapest merge order | O(n log n) | O(n) |
| [StableMarriage](<modules/Greedy/StableMarriage.cpp>) | Gale-Shapley matching | O(n^2) | O(n^2) |

Planned: [HuffmanCoding](<modules/Greedy/HuffmanCoding.cpp>)

### Numbers

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BinaryExponentiation](<modules/Numbers/BinaryExponentiation.cpp>) | Recursive and iterative power | O(log b) | O(1) iterative |
| [CatalanNumbers](<modules/Numbers/CatalanNumbers.cpp>) | Recursive and tabulated | O(n^2) tabulated | O(n) |
| [KaratsubaMultiplication](<modules/Numbers/KaratsubaMultiplication.cpp>) | Big number multiplication | O(n^1.585) | O(n) |
| [LongDivision](<modules/Numbers/LongDivision.cpp>) | Big number by small divisor | O(n) | O(n) |
| [LongMultiplication](<modules/Numbers/LongMultiplication.cpp>) | Schoolbook multiplication | O(n * m) | O(n + m) |
| [PrimalityTest](<modules/Numbers/PrimalityTest.cpp>) | 6k ± 1 trial division, sieve | O(sqrt(n)), sieve O(n log log n) | O(1), sieve O(n) |
| [ReverseNumber](<modules/Numbers/ReverseNumber.cpp>) | Reverse digits with overflow check | O(digits) | O(1) |

Planned: [ShannonEntropy](<modules/Numbers/ShannonEntropy.cpp>)

### Problems

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BookAllocation](<modules/Problems/BookAllocation.cpp>) | Binary search on the answer | O(n log(sum)) | O(1) |
| [DungeonMaster](<modules/Problems/DungeonMaster.cpp>) | Shortest path in a grid with BFS | O(n * m) | O(n * m) |

### Problems/Codechef

| Module | What it covers | Time | Space |
|---|---|---|---|
| [CHECKMATE](<modules/Problems/Codechef/CHECKMATE.cpp>) | Two rooks against a king | O(1) per test | O(1) |
| [MUSICHAIR](<modules/Problems/Codechef/MUSICHAIR.cpp>) | Count divisors | O(sqrt(n)) per test | O(1) |
| [NOV21C](<modules/Problems/Codechef/NOV21C.cpp>) | Compare petrol and diesel prices | O(1) per test | O(1) |

### Searching

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BinarySearch](<modules/Searching/BinarySearch.cpp>) | Binary search | O(log n) | O(1) |
| [InfinityBinarySearch](<modules/Searching/InfinityBinarySearch.cpp>) | Search with unknown size | O(log p), p = position | O(1) |

### Sorting

| Module | What it covers | Time | Space |
|---|---|---|---|
| [BubbleSort](<modules/Sorting/BubbleSort.cpp>) | Bubble sort | O(n^2) | O(1) |
| [CountingSort](<modules/Sorting/CountingSort.cpp>) | Counting sort | O(n + k), k = value range | O(n + k) |
| [GenericIteratorSort](<modules/Sorting/GenericIteratorSort.cpp>) | One sort for arrays and linked lists | O(n^2) | O(1) |
| [InsertionBinarySort](<modules/Sorting/InsertionBinarySort.cpp>) | Insertion sort with binary search | O(n^2) | O(1) |
| [InsertionSort](<modules/Sorting/InsertionSort.cpp>) | Insertion sort | O(n^2) | O(1) |
| [MergeSort](<modules/Sorting/MergeSort.cpp>) | Merge sort | O(n log n) | O(n) |
| [ParallelSort](<modules/Sorting/ParallelSort.cpp>) | Multithreaded merge sort benchmark | O(n log n) work | O(n) |
| [QuickSort](<modules/Sorting/QuickSort.cpp>) | Random pivot quick sort | O(n log n) average, O(n^2) worst | O(log n) average |
| [SelectionSort](<modules/Sorting/SelectionSort.cpp>) | Selection sort | O(n^2) | O(1) |

Planned: [RadixSort](<modules/Sorting/RadixSort.cpp>)

### String

| Module | What it covers | Time | Space |
|---|---|---|---|
| [DamerauLevenshteinDistance](<modules/String/DamerauLevenshteinDistance.cpp>) | Edit distance with transpositions | O(n * m) | O(n * m) |
| [DuplicateString](<modules/String/DuplicateString.cpp>) | Hash strings, then sort to group duplicates | O(total characters + n log n) | O(n) |
| [EncodingDecoding](<modules/String/EncodingDecoding.cpp>) | URL shortener in base 62 | O(L) per call, L = URL length | O(total characters) |
| [HammingDistance](<modules/String/HammingDistance.cpp>) | Differing positions | O(n) | O(1) |
| [LevenshteinDistance](<modules/String/LevenshteinDistance.cpp>) | Edit distance | O(n * m) | O(n * m) |
| [RabinKarp](<modules/String/RabinKarp.cpp>) | Rolling hash search | O(n + m) average | O(n) |

Planned: [KMP](<modules/String/KMP.cpp>), [StringCompression](<modules/String/StringCompression.cpp>)

### Systems

| Module | What it covers | Time | Space |
|---|---|---|---|
| [Disruptor](<modules/Systems/Disruptor.cpp>) | Lock-free many-producer, many-consumer ring buffer | O(1) per item, uncontended | O(capacity) |
| [Endianness](<modules/Systems/Endianness.cpp>) | Print the byte order of an integer | - | - |
| [MemoryAddress](<modules/Systems/MemoryAddress.cpp>) | How vectors, maps and moves use memory | - | - |

## Reference

- [Data structures overview](<Data Structures.png>)
- [Time complexity chart](Time_Complexity.png)
