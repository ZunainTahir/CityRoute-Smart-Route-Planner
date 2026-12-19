#include "Navigator.h"
#include "OSMParser.h"

Navigator::Navigator() {
    network = nullptr;
    router = nullptr;
    loaded = false;
}

Navigator::~Navigator() {
    delete network;
    delete router;
}

string Navigator::lowerText(const string& text) const {
    string result = "";
    int len = text.length();
    for (int i = 0; i < len; i++) {
        char c = text[i];
        if (c >= 'A' && c <= 'Z') {
            c = (char)(c + 32);
        }
        result = result + c;
    }
    return result;
}

const Edge* Navigator::findRoad(int from, int to) const {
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

bool Navigator::loadMap(const string& fileName) {
    if (loaded) {
        return false;
    }

    OSMParser parser;
    if (parser.loadMap(fileName, graph) < 0) {
        return false;
    }

    network = new MainNetwork(graph);
    int insideCount = 0;
    int* insideNodes = new int[network->size()];
    for (int i = 0; i < graph.getNodeCount(); i++) {
        if (network->contains(i)) {
            insideNodes[insideCount] = i;
            insideCount++;
        }
    }
    tree.buildFrom(graph, insideNodes, insideCount);
    delete[] insideNodes;

    places.build(graph, *network);
    router = new Router(graph);
    loaded = true;
    return true;
}

bool Navigator::isLoaded() const {
    return loaded;
}

const Graph& Navigator::getGraph() const {
    return graph;
}

const Router* Navigator::getRouter() const {
    return router;
}

int Navigator::getMainNetworkSize() const {
    if (!loaded) {
        return 0;
    }
    return network->size();
}

int Navigator::getPlaceCount() const {
    return places.getPlaceCount();
}

int Navigator::nearestNode(double lat, double lon, double* distanceKm) const {
    if (!loaded) {
        return -1;
    }
    return tree.nearest(lat, lon, distanceKm);
}

int Navigator::searchPlaces(const string& prefix, double lat, double lon, PlaceMatch results[], int maxResults) const {
    if (!loaded) {
        return 0;
    }
    return places.search(prefix, lat, lon, results, maxResults);
}

bool Navigator::findPlace(const string& name, int& node) const {
    if (!loaded) {
        return false;
    }
    return places.findPlace(name, node);
}

bool Navigator::route(int fromNode, int toNode, PathResult& result, Metric metric) const {
    if (!loaded) {
        return false;
    }
    return router->aStar(fromNode, toNode, result, metric);
}

int Navigator::getRouteSteps(const PathResult& route, RouteStep steps[], int maxSteps) const {
    int total = 0;
    string currentRoad = "";
    double roadKm = 0;

    for (int i = 0; i + 1 < route.nodeCount; i++) {
        const Edge* road = findRoad(route.nodes[i], route.nodes[i + 1]);
        if (road == nullptr) {
            continue;
        }
        if (road->roadName != currentRoad) {
            if (currentRoad != "" && total < maxSteps) {
                steps[total].road = currentRoad;
                steps[total].km = roadKm;
                total++;
            }
            currentRoad = road->roadName;
            roadKm = 0;
        }
        roadKm = roadKm + road->distanceKm;
    }
    if (currentRoad != "" && total < maxSteps) {
        steps[total].road = currentRoad;
        steps[total].km = roadKm;
        total++;
    }
    return total;
}

int Navigator::setRoadsClosed(const string& roadName, bool closed) {
    string wanted = lowerText(roadName);
    int changed = 0;
    int total = graph.getNodeCount();
    for (int i = 0; i < total; i++) {
        EdgeNode* p = graph.getNeighbors(i)->getHead();
        while (p != nullptr) {
            if (lowerText(p->data.roadName) == wanted) {
                graph.setEdgeBlocked(i, p->data.to, closed);
                changed++;
            }
            p = p->next;
        }
    }
    return changed;
}
