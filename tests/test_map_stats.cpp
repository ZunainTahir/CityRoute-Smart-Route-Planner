#include <iostream>
#include <string>
#include "Graph.h"
#include "MapStats.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

bool nearlyEqual(double a, double b) {
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    return diff < 0.000001;
}

void testEmptyGraph() {
    Graph graph;
    MapStats stats = calculateStats(graph);
    check(stats.nodeCount == 0, "no nodes");
    check(stats.edgeCount == 0, "no edges");
    check(stats.roadLengthKm == 0, "no road length");
    check(stats.averageEdgeKm == 0, "no average");
    check(stats.maxDegreeNode == -1, "no busiest junction");
    printStats(stats);
}

void testSmallGraph() {
    Graph graph;
    graph.addNode(10, 33.00, 73.00);
    graph.addNode(11, 33.00, 73.01);
    graph.addNode(12, 33.01, 73.01);
    graph.addNode(13, 33.01, 73.00);
    graph.addNode(14, 33.02, 73.02);
    graph.addEdge(0, 1, 1.0, 2.0, "First Road", false);
    graph.addEdge(1, 2, 2.0, 4.0, "Long Road", false);
    graph.addEdge(2, 3, 0.5, 1.0, "Short Road", true);

    MapStats stats = calculateStats(graph);
    check(stats.nodeCount == 5, "five nodes");
    check(stats.edgeCount == 5, "five directed edges");
    check(stats.twoWayEdges == 4, "four edges have a way back");
    check(stats.oneWayEdges == 1, "one edge is one way");
    check(nearlyEqual(stats.roadLengthKm, 3.5), "road length counts two-way roads once");
    check(nearlyEqual(stats.averageEdgeKm, 1.3), "average edge length");
    check(nearlyEqual(stats.shortestEdgeKm, 0.5), "shortest edge");
    check(nearlyEqual(stats.longestEdgeKm, 2.0), "longest edge");
    check(stats.longestRoadName == "Long Road", "longest road name");
    check(stats.isolatedNodes == 2, "nodes 3 and 4 have no road leaving");
    check(stats.degreeCount[0] == 2, "two nodes with 0 roads");
    check(stats.degreeCount[1] == 1, "one node with 1 road");
    check(stats.degreeCount[2] == 2, "two nodes with 2 roads");
    check(stats.maxDegree == 2, "highest number of roads is 2");
    check(stats.maxDegreeNode == 1, "node 1 is the first with 2 roads");
    check(nearlyEqual(stats.minLat, 33.00) && nearlyEqual(stats.maxLat, 33.02), "latitude range");
    check(nearlyEqual(stats.minLon, 73.00) && nearlyEqual(stats.maxLon, 73.02), "longitude range");
    printStats(stats);
}

void testBusyJunction() {
    Graph graph;
    graph.addNode(1, 33.0, 73.0);
    for (int i = 0; i < 7; i++) {
        int leaf = graph.addNode(100 + i, 33.0 + 0.001 * (i + 1), 73.0);
        graph.addEdge(0, leaf, 0.1, 0.2, "Spoke", false);
    }

    MapStats stats = calculateStats(graph);
    check(stats.degreeCount[5] == 1, "the centre counts in the 5 or more group");
    check(stats.degreeCount[1] == 7, "seven leaves with 1 road");
    check(stats.maxDegree == 7, "centre has 7 roads");
    check(stats.maxDegreeNode == 0, "centre is node 0");
    check(stats.oneWayEdges == 0, "every spoke has a way back");
    check(stats.twoWayEdges == 14, "14 directed edges");
}

int main() {
    testEmptyGraph();
    testSmallGraph();
    testBusyJunction();

    if (failures == 0) {
        cout << "test_map_stats: all passed" << endl;
        return 0;
    }
    cout << "test_map_stats: " << failures << " failed" << endl;
    return 1;
}
