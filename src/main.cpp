#include <iostream>
#include <string>
#include <cstdlib>
#include "Graph.h"
#include "OSMParser.h"
#include "MapStats.h"
#include "MainNetwork.h"
#include "KDTree.h"
#include "Router.h"
using namespace std;

const Edge* findRoad(const Graph& graph, int from, int to) {
    const Edge* best = nullptr;
    EdgeNode* p = graph.getNeighbors(from)->getHead();
    while (p != nullptr) {
        if (p->data.to == to && !p->data.blocked) {
            if (best == nullptr || p->data.distanceKm < best->distanceKm) {
                best = &p->data;
            }
        }
        p = p->next;
    }
    return best;
}

void printRoute(const Graph& graph, const PathResult& route) {
    string currentRoad = "";
    double roadKm = 0;
    for (int i = 0; i + 1 < route.nodeCount; i++) {
        const Edge* road = findRoad(graph, route.nodes[i], route.nodes[i + 1]);
        if (road == nullptr) {
            continue;
        }
        if (road->roadName != currentRoad) {
            if (currentRoad != "") {
                cout << "  " << currentRoad << " for " << roadKm << " km" << endl;
            }
            currentRoad = road->roadName;
            roadKm = 0;
        }
        roadKm = roadKm + road->distanceKm;
    }
    if (currentRoad != "") {
        cout << "  " << currentRoad << " for " << roadKm << " km" << endl;
    }
}

void printPlace(const Graph& graph, string label, int index) {
    const Node* node = graph.getNode(index);
    cout << label << " node " << index;
    if (node != nullptr) {
        cout << " (" << node->lat << ", " << node->lon << ")";
    }
    cout << endl;
}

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

    MainNetwork network(graph);
    cout << endl;
    cout.precision(1);
    cout << "Main road network: " << network.size() << " of " << graph.getNodeCount() << " nodes";
    if (graph.getNodeCount() > 0) {
        cout << " (" << network.size() * 100.0 / graph.getNodeCount() << "%)";
    }
    cout << endl;

    KDTree tree;
    int* insideNodes = new int[network.size()];
    int insideCount = 0;
    for (int i = 0; i < graph.getNodeCount(); i++) {
        if (network.contains(i)) {
            insideNodes[insideCount] = i;
            insideCount++;
        }
    }
    tree.buildFrom(graph, insideNodes, insideCount);
    delete[] insideNodes;

    double centreLat = (stats.minLat + stats.maxLat) / 2;
    double centreLon = (stats.minLon + stats.maxLon) / 2;
    double distanceKm = 0;
    int nearestNode = tree.nearest(centreLat, centreLon, &distanceKm);
    cout.precision(0);
    cout << "Nearest road node to the centre of the map: node " << nearestNode
         << ", " << distanceKm * 1000 << " m away" << endl;

    int from = network.firstNode();
    int to = network.lastNode();
    if (argc > 3) {
        from = atoi(argv[2]);
        to = atoi(argv[3]);
    }

    cout << endl;
    cout.precision(5);
    printPlace(graph, "From", from);
    printPlace(graph, "To", to);

    Router router(graph);
    PathResult route;
    if (!router.dijkstra(from, to, route)) {
        cout << "No route found between these two nodes" << endl;
        return 0;
    }

    cout.precision(2);
    cout << "Distance: " << route.totalDistanceKm << " km" << endl;
    cout << "Time: " << route.totalTimeMin << " min" << endl;
    cout << "Nodes on the path: " << route.nodeCount << endl;
    cout << "Nodes settled by Dijkstra: " << route.nodesVisited << endl;

    PathResult guided;
    if (router.aStar(from, to, guided)) {
        cout << "Nodes settled by A*: " << guided.nodesVisited
             << " (same distance: " << guided.totalDistanceKm << " km)" << endl;
    }

    cout << "Roads to follow:" << endl;
    printRoute(graph, route);

    PathResult fewest;
    if (router.bfs(from, to, fewest)) {
        cout << "Fewest road segments: " << fewest.nodeCount - 1 << " segments, "
             << fewest.totalDistanceKm << " km" << endl;
    }
    return 0;
}
