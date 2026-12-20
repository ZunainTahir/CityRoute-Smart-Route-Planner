# CityRoute - Smart Route Planner

An offline C++ route planning engine for Islamabad and Rawalpindi. It reads an OpenStreetMap extract, builds a weighted road graph and finds shortest or fastest routes with Dijkstra and A*.

Course: CS-214 Data Structures and Algorithms, Fall 2026, GIKI.
Team: Sohaab (2025357), Aimal (2025402), Zunain Tahir (2025667).

## Build and run (Windows, PowerShell)

    $core = Get-ChildItem src -Filter *.cpp | Where-Object { $_.Name -ne "main.cpp" } | ForEach-Object { $_.FullName }
    g++ -std=c++17 -Wall -Wextra -Iinclude -static src/main.cpp $core -o cityroute.exe
    .\cityroute.exe data\sample.osm

The first account that registers becomes the administrator. Later registrations are commuters.

## Build and test with CMake

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

## Features

- Registration, hashed passwords, commuter and administrator roles, accounts saved in data/users.txt
- OpenStreetMap loading into a weighted adjacency-list graph
- Place search with trie autocomplete, ranked by distance, and nearest-road snapping with a KD-tree
- Shortest and fastest routes with Dijkstra and A*, road-by-road directions
- Multi-stop trip planner: doubly linked itinerary, undo stack, recursive best visiting order
- Trip history saved in data/trips.txt and recent searches in a fixed-size queue
- Administrator tools: list and remove users, close and reopen roads, map statistics, performance analysis, map reload

## Data structures used

| Part | Structure |
| --- | --- |
| Road graph | Adjacency lists (singly linked lists) |
| Routing | Min-heap, stack for path rebuilding |
| Place search | Trie, KD-tree, merge sort |
| Trip planner | Doubly linked list, linked stack for undo, recursion |
| Recent searches | Array queue |
| Accounts | Hash map |

Time complexities are in docs/complexity.md and benchmark results in docs/routing_benchmark.csv.

## Layout

- include/ and src/: the engine and the menu screens
- tests/: 28 unit tests
- benchmarks/: routing, KD-tree and sorting benchmarks
- data/sample.osm: Islamabad-Rawalpindi extract
