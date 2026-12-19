# Time complexity of CityRoute

V = number of nodes, E = number of directed edges, n = number of items, L = length of a word, k = number of results, d = number of roads leaving one node, s = number of stops.

## Data structures

| Structure | Operation | Time | Used for |
|---|---|---|---|
| ArrayStack | push (amortised), pop, peek | O(1) | rebuilding a route from the end |
| LinkedStack | push, pop, peek | O(1) | iterative depth-first search, undo history |
| ArrayQueue (circular) | enqueue (amortised), dequeue | O(1) | recent searches |
| LinkedQueue | enqueue, dequeue | O(1) | breadth-first search, main network |
| SinglyLinkedList | pushFront, pushBack, popFront | O(1) | road lists of every node |
| SinglyLinkedList | at, insertAt, removeAt | O(n) | |
| DoublyLinkedList | pushFront, pushBack, popFront, popBack | O(1) | trip stops |
| DoublyLinkedList | at, insertAt, removeAt, moveItem | O(n), walking from the nearer end | trip stops |
| MinHeap (array) | push, pop | O(log n) | Dijkstra and A* |
| Hash map (unordered_map) | find, insert | O(1) on average | OSM id to node, users |
| Trie | insert, find | O(L) | road names |
| Trie | autocomplete | O(L + nodes visited until k words are found) | road name search |
| KD-tree | build | O(n log^2 n), because every level sorts its part | nearest road node |
| KD-tree | nearest | O(log n) on average, O(n) at worst | |
| Merge sort | sort | O(n log n), O(n) extra space | KD-tree build, ranking places |
| Graph | addNode, addEdge, indexOfOsmId | O(1) on average | |
| Graph | visiting the roads of one node | O(d) | |

## Algorithms

| Algorithm | Time | Notes |
|---|---|---|
| Reading the OSM file | O(size of the file), three passes | roads, nodes, then edges |
| Map statistics | O(V + E * d) | the reverse road check costs O(d) per edge |
| Breadth-first search | O(V + E) | fewest road segments |
| Depth-first search (with a stack) | O(V + E) | can a route exist |
| Main network | O(V + E) | two reachability searches and one component search |
| Dijkstra with a binary heap | O((V + E) log V) | shortest distance or time |
| A* | O((V + E) log V) at worst | usually settles far fewer nodes |
| Haversine distance | O(1) | |
| Best order of s stops | O(s * s!) at worst, with pruning | s is at most 8 |

## Measured

Run the benchmarks and keep the printed tables for the report:

- `benchmarks/bench_structures.cpp` compares array and linked stacks and queues and writes `docs/structures_benchmark.csv`.
- `benchmarks/bench_routing.cpp` compares Dijkstra with A*, a plain scan with the KD-tree, and insertion sort with merge sort, and writes `docs/routing_benchmark.csv`.
