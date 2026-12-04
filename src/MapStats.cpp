#include "MapStats.h"
#include <iostream>

bool hasReverseEdge(const Graph& graph, int from, int to) {
    EdgeNode* p = graph.getNeighbors(to)->getHead();
    while (p != nullptr) {
        if (p->data.to == from) {
            return true;
        }
        p = p->next;
    }
    return false;
}

MapStats calculateStats(const Graph& graph) {
    MapStats stats;
    stats.nodeCount = graph.getNodeCount();
    stats.edgeCount = graph.getEdgeCount();

    double twoWayKm = 0;
    double oneWayKm = 0;
    double allKm = 0;
    int edgesSeen = 0;

    for (int i = 0; i < stats.nodeCount; i++) {
        const Node* node = graph.getNode(i);
        if (i == 0) {
            stats.minLat = node->lat;
            stats.maxLat = node->lat;
            stats.minLon = node->lon;
            stats.maxLon = node->lon;
        }
        if (node->lat < stats.minLat) stats.minLat = node->lat;
        if (node->lat > stats.maxLat) stats.maxLat = node->lat;
        if (node->lon < stats.minLon) stats.minLon = node->lon;
        if (node->lon > stats.maxLon) stats.maxLon = node->lon;

        const SinglyLinkedList<Edge>* roads = graph.getNeighbors(i);
        int degree = roads->size();
        if (degree == 0) {
            stats.isolatedNodes++;
        }
        if (degree > stats.maxDegree) {
            stats.maxDegree = degree;
            stats.maxDegreeNode = i;
        }
        if (degree > 5) {
            stats.degreeCount[5]++;
        } else {
            stats.degreeCount[degree]++;
        }

        EdgeNode* p = roads->getHead();
        while (p != nullptr) {
            double km = p->data.distanceKm;
            if (edgesSeen == 0 || km < stats.shortestEdgeKm) {
                stats.shortestEdgeKm = km;
            }
            if (edgesSeen == 0 || km > stats.longestEdgeKm) {
                stats.longestEdgeKm = km;
                stats.longestRoadName = p->data.roadName;
            }
            allKm = allKm + km;

            if (hasReverseEdge(graph, i, p->data.to)) {
                stats.twoWayEdges++;
                twoWayKm = twoWayKm + km;
            } else {
                stats.oneWayEdges++;
                oneWayKm = oneWayKm + km;
            }
            edgesSeen++;
            p = p->next;
        }
    }

    if (edgesSeen > 0) {
        stats.averageEdgeKm = allKm / edgesSeen;
    }
    stats.roadLengthKm = twoWayKm / 2 + oneWayKm;
    return stats;
}

void printStats(const MapStats& stats) {
    cout.setf(ios::fixed);
    cout.precision(2);

    cout << "Nodes: " << stats.nodeCount << endl;
    cout << "Directed edges: " << stats.edgeCount << endl;
    cout << "Two-way edges: " << stats.twoWayEdges << endl;
    cout << "One-way edges: " << stats.oneWayEdges;
    if (stats.edgeCount > 0) {
        cout << " (" << stats.oneWayEdges * 100.0 / stats.edgeCount << "%)";
    }
    cout << endl;

    cout << "Road length: " << stats.roadLengthKm << " km" << endl;
    cout.precision(3);
    cout << "Average edge: " << stats.averageEdgeKm << " km" << endl;
    cout << "Shortest edge: " << stats.shortestEdgeKm << " km" << endl;
    cout << "Longest edge: " << stats.longestEdgeKm << " km (" << stats.longestRoadName << ")" << endl;

    cout << "Nodes with no road leaving: " << stats.isolatedNodes << endl;
    for (int i = 1; i < 5; i++) {
        cout << "Nodes with " << i << " road(s) leaving: " << stats.degreeCount[i] << endl;
    }
    cout << "Nodes with 5 or more roads leaving: " << stats.degreeCount[5] << endl;
    cout << "Busiest junction: node " << stats.maxDegreeNode << " with " << stats.maxDegree << " roads" << endl;

    cout.precision(5);
    cout << "Area: latitude " << stats.minLat << " to " << stats.maxLat
         << ", longitude " << stats.minLon << " to " << stats.maxLon << endl;
}
