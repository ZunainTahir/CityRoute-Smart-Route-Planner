#pragma once
#include <string>
#include "Graph.h"
using namespace std;

struct MapStats {
    int nodeCount;
    int edgeCount;
    int twoWayEdges;
    int oneWayEdges;
    int isolatedNodes;
    int degreeCount[6];
    int maxDegree;
    int maxDegreeNode;
    double roadLengthKm;
    double averageEdgeKm;
    double shortestEdgeKm;
    double longestEdgeKm;
    string longestRoadName;
    double minLat;
    double maxLat;
    double minLon;
    double maxLon;

    MapStats() {
        nodeCount = 0;
        edgeCount = 0;
        twoWayEdges = 0;
        oneWayEdges = 0;
        isolatedNodes = 0;
        for (int i = 0; i < 6; i++) {
            degreeCount[i] = 0;
        }
        maxDegree = 0;
        maxDegreeNode = -1;
        roadLengthKm = 0;
        averageEdgeKm = 0;
        shortestEdgeKm = 0;
        longestEdgeKm = 0;
        longestRoadName = "";
        minLat = 0;
        maxLat = 0;
        minLon = 0;
        maxLon = 0;
    }
};

MapStats calculateStats(const Graph& graph);
void printStats(const MapStats& stats);
