#include <iostream>
#include <string>
#include "Navigator.h"
#include "MapStats.h"
using namespace std;

void printMatches(string label, PlaceMatch matches[], int count) {
    cout << label << endl;
    for (int i = 0; i < count; i++) {
        cout << "  " << i + 1 << ". " << matches[i].name << " (node " << matches[i].node
             << ", " << matches[i].distanceKm << " km from the map centre)" << endl;
    }
}

int main(int argc, char* argv[]) {
    string fileName = "data/sample.osm";
    if (argc > 1) {
        fileName = argv[1];
    }

    Navigator navigator;
    if (!navigator.loadMap(fileName)) {
        cout << "Could not open " << fileName << endl;
        return 1;
    }

    cout.setf(ios::fixed);
    cout.precision(2);
    cout << "CityRoute - Smart Route Planner" << endl;
    cout << "Map file: " << fileName << endl;
    MapStats stats = calculateStats(navigator.getGraph());
    cout << "Nodes: " << stats.nodeCount << endl;
    cout << "Directed edges: " << stats.edgeCount << endl;
    cout << "Main road network: " << navigator.getMainNetworkSize() << " nodes" << endl;
    cout << "Named roads you can search for: " << navigator.getPlaceCount() << endl;

    double centreLat = (stats.minLat + stats.maxLat) / 2;
    double centreLon = (stats.minLon + stats.maxLon) / 2;
    double metres = 0;
    int centreNode = navigator.nearestNode(centreLat, centreLon, &metres);
    cout.precision(0);
    cout << "Nearest road node to the map centre: node " << centreNode << ", " << metres * 1000 << " m away" << endl;
    cout.precision(2);

    PlaceMatch matches[10];
    if (argc < 4) {
        int found = navigator.searchPlaces("", centreLat, centreLon, matches, 10);
        printMatches("Some roads near the centre to try (run again with two road names):", matches, found);
        return 0;
    }

    PlaceMatch first[5];
    PlaceMatch second[5];
    int firstCount = navigator.searchPlaces(argv[2], centreLat, centreLon, first, 5);
    int secondCount = navigator.searchPlaces(argv[3], centreLat, centreLon, second, 5);
    cout << endl;
    printMatches(string("Matches for '") + argv[2] + "':", first, firstCount);
    printMatches(string("Matches for '") + argv[3] + "':", second, secondCount);
    if (firstCount == 0 || secondCount == 0) {
        cout << "No road found for one of the names" << endl;
        return 0;
    }

    PathResult route;
    if (!navigator.route(first[0].node, second[0].node, route)) {
        cout << "No route found between " << first[0].name << " and " << second[0].name << endl;
        return 0;
    }

    cout << endl;
    cout << "Route from " << first[0].name << " to " << second[0].name << endl;
    cout << "Distance: " << route.totalDistanceKm << " km" << endl;
    cout << "Time: " << route.totalTimeMin << " min" << endl;
    cout << "Nodes settled by A*: " << route.nodesVisited << endl;
    cout << "Roads to follow:" << endl;

    RouteStep steps[200];
    int stepCount = navigator.getRouteSteps(route, steps, 200);
    for (int i = 0; i < stepCount; i++) {
        cout << "  " << steps[i].road << " for " << steps[i].km << " km" << endl;
    }
    return 0;
}
