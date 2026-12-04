#include <iostream>
#include <string>
#include "Graph.h"
#include "OSMParser.h"
#include "MapStats.h"
using namespace std;

int main(int argc, char* argv[]) {
    string fileName = "data/sample.osm";
    if (argc > 1) {
        fileName = argv[1];
    }

    Graph graph;
    OSMParser parser;
    int roads = parser.loadMap(fileName, graph);
    if (roads < 0) {
        cout << "Could not open " << fileName << endl;
        return 1;
    }

    cout << "CityRoute - Smart Route Planner" << endl;
    cout << "Map file: " << fileName << endl;
    cout << "Road segments: " << roads << endl;
    MapStats stats = calculateStats(graph);
    printStats(stats);
    return 0;
}
