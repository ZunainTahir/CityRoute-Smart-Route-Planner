#include <iostream>
#include <string>
#include "Graph.h"
#include "Router.h"
#include "Utils.h"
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

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

double randomBetween(long long& seed, double low, double high) {
    return low + (high - low) * nextRandom(seed, 1000000) / 1000000.0;
}

bool hasEdge(const Graph& g, int from, int to) {
    EdgeNode* p = g.getNeighbors(from)->getHead();
    while (p != nullptr) {
        if (p->data.to == to) {
            return true;
        }
        p = p->next;
    }
    return false;
}

bool pathIsConnected(const Graph& g, const PathResult& result) {
    for (int i = 0; i + 1 < result.nodeCount; i++) {
        if (!hasEdge(g, result.nodes[i], result.nodes[i + 1])) {
            return false;
        }
    }
    return true;
}

void addRoad(Graph& g, int a, int b, double stretch, double speed, bool oneWay) {
    const Node* from = g.getNode(a);
    const Node* to = g.getNode(b);
    double km = Utils::haversineKm(from->lat, from->lon, to->lat, to->lon) * stretch;
    g.addEdge(a, b, km, km / speed * 60, "road", oneWay);
}

void testGridMatchesDijkstra() {
    int size = 30;
    Graph g;
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            g.addNode(1000 + r * size + c, 33.60 + r * 0.001, 73.00 + c * 0.001);
        }
    }
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            int here = r * size + c;
            if (c + 1 < size) {
                addRoad(g, here, here + 1, 1.0, 25, false);
            }
            if (r + 1 < size) {
                addRoad(g, here, here + size, 1.0, 25, false);
            }
        }
    }

    Router router(g);
    PathResult slow;
    PathResult guided;
    int last = size * size - 1;
    check(router.dijkstra(0, last, slow), "dijkstra crosses the grid");
    check(router.aStar(0, last, guided), "a star crosses the grid");
    check(nearlyEqual(slow.totalDistanceKm, guided.totalDistanceKm), "same distance");
    check(nearlyEqual(slow.totalTimeMin, guided.totalTimeMin), "same time");
    check(guided.nodes[0] == 0 && guided.nodes[guided.nodeCount - 1] == last, "path starts and ends right");
    check(pathIsConnected(g, guided), "every step is a real road");
    check(guided.nodesVisited <= slow.nodesVisited, "a star does not settle more nodes than dijkstra");
}

void testSpokesShowTheSavings() {
    Graph g;
    int centre = g.addNode(1, 33.65, 73.05);
    int dLat[] = {1, 1, 0, -1, -1, -1, 0, 1};
    int dLon[] = {0, 1, 1, 1, 0, -1, -1, -1};
    int length = 200;

    for (int s = 0; s < 8; s++) {
        int before = centre;
        for (int k = 1; k <= length; k++) {
            int id = g.addNode(100 + s * 1000 + k, 33.65 + dLat[s] * k * 0.001, 73.05 + dLon[s] * k * 0.001);
            addRoad(g, before, id, 1.0, 40, false);
            before = id;
        }
    }

    int target = g.indexOfOsmId(100 + 0 * 1000 + 150);
    Router router(g);
    PathResult slow;
    PathResult guided;
    router.dijkstra(centre, target, slow);
    router.aStar(centre, target, guided);
    check(nearlyEqual(slow.totalDistanceKm, guided.totalDistanceKm), "same distance along the spoke");
    check(guided.nodeCount == 151, "path has 151 nodes");
    check(guided.nodesVisited * 3 < slow.nodesVisited, "a star settles far fewer nodes than dijkstra");
}

void testRandomRoadsAgainstDijkstra() {
    long long seed = 8080;
    int n = 400;
    Graph g;
    for (int i = 0; i < n; i++) {
        g.addNode(2000 + i, randomBetween(seed, 33.60, 33.65), randomBetween(seed, 73.00, 73.05));
    }
    double speeds[] = {15, 25, 35, 50, 100};
    for (int i = 0; i < 1200; i++) {
        int a = nextRandom(seed, n);
        int b = nextRandom(seed, n);
        double stretch = 1.0 + nextRandom(seed, 50) / 100.0;
        double speed = speeds[nextRandom(seed, 5)];
        bool oneWay = nextRandom(seed, 5) == 0;
        addRoad(g, a, b, stretch, speed, oneWay);
    }
    for (int i = 0; i < 40; i++) {
        g.setEdgeBlocked(nextRandom(seed, n), nextRandom(seed, n), true);
    }

    Router router(g);
    PathResult slow;
    PathResult guided;
    bool distanceMatches = true;
    bool timeMatches = true;
    bool pathsAreReal = true;
    int found = 0;
    int dijkstraTotal = 0;
    int aStarTotal = 0;

    for (int i = 0; i < 300; i++) {
        int from = nextRandom(seed, n);
        int to = nextRandom(seed, n);

        bool a = router.dijkstra(from, to, slow, BY_DISTANCE);
        bool b = router.aStar(from, to, guided, BY_DISTANCE);
        if (a != b) {
            distanceMatches = false;
        } else if (a) {
            found++;
            dijkstraTotal += slow.nodesVisited;
            aStarTotal += guided.nodesVisited;
            if (!nearlyEqual(slow.totalDistanceKm, guided.totalDistanceKm)) {
                distanceMatches = false;
            }
            if (!pathIsConnected(g, guided)) {
                pathsAreReal = false;
            }
        }

        a = router.dijkstra(from, to, slow, BY_TIME);
        b = router.aStar(from, to, guided, BY_TIME);
        if (a != b) {
            timeMatches = false;
        } else if (a && !nearlyEqual(slow.totalTimeMin, guided.totalTimeMin)) {
            timeMatches = false;
        }
    }

    check(found > 100, "enough routes were found to make the test meaningful");
    check(distanceMatches, "a star and dijkstra agree on every distance");
    check(timeMatches, "a star and dijkstra agree on every time");
    check(pathsAreReal, "every a star path follows real roads");
    check(aStarTotal < dijkstraTotal, "a star settles fewer nodes overall");
}

void testEdgeCases() {
    Graph g;
    int a = g.addNode(1, 33.60, 73.00);
    int b = g.addNode(2, 33.60, 73.01);
    int c = g.addNode(3, 33.60, 73.02);
    int d = g.addNode(4, 33.70, 73.10);
    addRoad(g, a, b, 1.0, 25, true);
    addRoad(g, b, c, 1.0, 25, false);

    Router router(g);
    PathResult result;
    check(router.aStar(a, a, result) && result.nodeCount == 1, "from a node to itself");
    check(result.nodesVisited == 1, "one node settled");
    check(router.aStar(a, c, result) && result.nodeCount == 3, "route along the roads");
    check(!router.aStar(c, a, result), "no route against the one-way road");
    check(result.nodeCount == 0 && result.nodes == nullptr, "failed search leaves an empty result");
    check(!router.aStar(a, d, result), "no route to a separate node");
    check(!router.aStar(-1, 1, result), "negative source");
    check(!router.aStar(0, 9, result), "destination too big");

    g.setEdgeBlocked(b, c, true);
    check(!router.aStar(a, c, result), "closed road is respected");
    g.setEdgeBlocked(b, c, false);
    check(router.aStar(a, c, result), "reopened road is used");
    check(router.aStar(a, b, result) && result.nodeCount == 2, "second search replaces the first");
}

int main() {
    testGridMatchesDijkstra();
    testSpokesShowTheSavings();
    testRandomRoadsAgainstDijkstra();
    testEdgeCases();

    if (failures == 0) {
        cout << "test_astar: all passed" << endl;
        return 0;
    }
    cout << "test_astar: " << failures << " failed" << endl;
    return 1;
}
