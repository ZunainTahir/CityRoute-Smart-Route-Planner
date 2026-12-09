#include <iostream>
#include <string>
#include "Graph.h"
#include "Router.h"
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

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

double slowShortest(const Graph& g, int source, int destination, bool useTime) {
    int n = g.getNodeCount();
    double* dist = new double[n];
    bool* done = new bool[n];
    for (int i = 0; i < n; i++) {
        dist[i] = 1e18;
        done[i] = false;
    }
    dist[source] = 0;

    for (int round = 0; round < n; round++) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (!done[i] && dist[i] < 1e18 && (best == -1 || dist[i] < dist[best])) {
                best = i;
            }
        }
        if (best == -1) {
            break;
        }
        done[best] = true;
        EdgeNode* p = g.getNeighbors(best)->getHead();
        while (p != nullptr) {
            double weight = p->data.distanceKm;
            if (useTime) {
                weight = p->data.timeMin;
            }
            if (!p->data.blocked && dist[best] + weight < dist[p->data.to]) {
                dist[p->data.to] = dist[best] + weight;
            }
            p = p->next;
        }
    }

    double answer = dist[destination];
    if (answer >= 1e18) {
        answer = -1;
    }
    delete[] dist;
    delete[] done;
    return answer;
}

void testTriangleAndMetrics() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 1, 1);
    g.addEdge(a, b, 1, 2, "AB", false);
    g.addEdge(b, c, 1, 2, "BC", false);
    g.addEdge(a, c, 5, 3, "AC", false);

    Router router(g);
    PathResult byDistance;
    check(router.dijkstra(a, c, byDistance, BY_DISTANCE), "route found by distance");
    check(byDistance.nodeCount == 3, "distance route has 3 nodes");
    check(byDistance.nodes[0] == a && byDistance.nodes[1] == b && byDistance.nodes[2] == c, "distance route goes through b");
    check(nearlyEqual(byDistance.totalDistanceKm, 2), "distance route is 2 km");
    check(nearlyEqual(byDistance.totalTimeMin, 4), "distance route takes 4 min");

    PathResult byTime;
    check(router.dijkstra(a, c, byTime, BY_TIME), "route found by time");
    check(byTime.nodeCount == 2, "time route has 2 nodes");
    check(byTime.nodes[0] == a && byTime.nodes[1] == c, "time route goes straight");
    check(nearlyEqual(byTime.totalDistanceKm, 5), "time route is 5 km");
    check(nearlyEqual(byTime.totalTimeMin, 3), "time route takes 3 min");

    check(nearlyEqual(router.shortestDistanceKm(a, c), 2), "shortestDistanceKm gives 2");
    check(nearlyEqual(router.shortestDistanceKm(c, a), 2), "and the same way back");
}

void testSameNode() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    g.addNode(2, 0, 1);
    Router router(g);
    PathResult result;
    check(router.dijkstra(a, a, result), "route from a node to itself");
    check(result.nodeCount == 1 && result.nodes[0] == a, "path is just that node");
    check(result.totalDistanceKm == 0 && result.totalTimeMin == 0, "no distance and no time");
    check(result.nodesVisited == 1, "one node settled");
}

void testOneWay() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 0, 2);
    g.addEdge(a, b, 1, 1, "oneway", true);
    g.addEdge(b, c, 1, 1, "twoway", false);

    Router router(g);
    PathResult result;
    check(router.dijkstra(a, c, result), "a to c works");
    check(!router.dijkstra(c, a, result), "c to a has no route against the one-way road");
    check(result.nodeCount == 0 && result.nodes == nullptr, "failed search leaves an empty result");
    check(router.shortestDistanceKm(c, a) == -1, "shortestDistanceKm gives -1 when there is no route");
}

void testUnreachable() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 5, 5);
    int d = g.addNode(4, 5, 6);
    g.addEdge(a, b, 1, 1, "left", false);
    g.addEdge(c, d, 1, 1, "right", false);

    Router router(g);
    PathResult result;
    check(!router.dijkstra(a, d, result), "no route between separate parts");
    check(result.nodesVisited == 2, "only the two connected nodes were settled");
}

void testBlockedRoads() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 0, 2);
    int d = g.addNode(4, 1, 1);
    g.addEdge(a, b, 1, 1, "AB", false);
    g.addEdge(b, c, 1, 1, "BC", false);
    g.addEdge(a, d, 2, 2, "AD", false);
    g.addEdge(d, c, 2, 2, "DC", false);

    Router router(g);
    PathResult result;
    router.dijkstra(a, c, result);
    check(nearlyEqual(result.totalDistanceKm, 2) && result.nodes[1] == b, "open roads go through b");

    g.setEdgeBlocked(a, b, true);
    router.dijkstra(a, c, result);
    check(nearlyEqual(result.totalDistanceKm, 4) && result.nodes[1] == d, "closed road makes the route go through d");

    g.setEdgeBlocked(a, d, true);
    check(!router.dijkstra(a, c, result), "no route when both roads are closed");

    g.setEdgeBlocked(a, b, false);
    router.dijkstra(a, c, result);
    check(nearlyEqual(result.totalDistanceKm, 2) && result.nodes[1] == b, "reopened road is used again");
}

void testBadInput() {
    Graph g;
    g.addNode(1, 0, 0);
    g.addNode(2, 0, 1);
    Router router(g);
    PathResult result;
    check(!router.dijkstra(-1, 1, result), "negative source");
    check(!router.dijkstra(0, 2, result), "destination too big");
    check(!router.dijkstra(5, 0, result), "source too big");

    Graph empty;
    Router emptyRouter(empty);
    check(!emptyRouter.dijkstra(0, 0, result), "empty graph");
}

void testReuseResult() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 0, 2);
    g.addEdge(a, b, 1, 1, "AB", false);
    g.addEdge(b, c, 1, 1, "BC", false);

    Router router(g);
    PathResult result;
    router.dijkstra(a, c, result);
    check(result.nodeCount == 3, "first search has 3 nodes");
    router.dijkstra(a, b, result);
    check(result.nodeCount == 2 && result.nodes[1] == b, "second search replaces the first");
    router.dijkstra(c, c, result);
    check(result.nodeCount == 1, "third search replaces the second");
}

void testLineStopsEarly() {
    Graph g;
    int n = 1000;
    for (int i = 0; i < n; i++) {
        g.addNode(100 + i, 0, i * 0.001);
    }
    for (int i = 0; i + 1 < n; i++) {
        g.addEdge(i, i + 1, 1, 1, "line", false);
    }

    Router router(g);
    PathResult result;
    check(router.dijkstra(0, 5, result), "route along the line");
    check(result.nodesVisited == 6, "only 6 nodes were settled, the search stops at the target");
    check(nearlyEqual(result.totalDistanceKm, 5), "5 km along the line");
}

void testGrid() {
    int size = 40;
    Graph g;
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            g.addNode(1000 + r * size + c, r * 0.001, c * 0.001);
        }
    }
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            int here = r * size + c;
            if (c + 1 < size) {
                g.addEdge(here, here + 1, 1, 2, "row", false);
            }
            if (r + 1 < size) {
                g.addEdge(here, here + size, 1, 2, "column", false);
            }
        }
    }

    Router router(g);
    PathResult result;
    int last = size * size - 1;
    check(router.dijkstra(0, last, result), "route across the grid");
    check(nearlyEqual(result.totalDistanceKm, 78), "78 km across a 40 by 40 grid");
    check(nearlyEqual(result.totalTimeMin, 156), "156 minutes");
    check(result.nodeCount == 79, "79 nodes on the path");
    check(result.nodes[0] == 0 && result.nodes[78] == last, "starts and ends in the right corners");
    check(pathIsConnected(g, result), "every step of the path is a real road");
}

void testAgainstSlowVersion() {
    long long seed = 2024;
    int n = 300;
    Graph g;
    for (int i = 0; i < n; i++) {
        g.addNode(5000 + i, i * 0.001, 0);
    }
    for (int i = 0; i < 900; i++) {
        int from = nextRandom(seed, n);
        int to = nextRandom(seed, n);
        double km = 1 + nextRandom(seed, 50);
        double minutes = 1 + nextRandom(seed, 50);
        bool oneWay = nextRandom(seed, 4) == 0;
        g.addEdge(from, to, km, minutes, "road", oneWay);
    }
    for (int i = 0; i < 30; i++) {
        g.setEdgeBlocked(nextRandom(seed, n), nextRandom(seed, n), true);
    }

    Router router(g);
    PathResult result;
    bool distanceMatches = true;
    bool timeMatches = true;
    bool pathsAreReal = true;
    int routesFound = 0;

    for (int i = 0; i < 300; i++) {
        int from = nextRandom(seed, n);
        int to = nextRandom(seed, n);

        double slowKm = slowShortest(g, from, to, false);
        bool found = router.dijkstra(from, to, result, BY_DISTANCE);
        if (found != (slowKm >= 0)) {
            distanceMatches = false;
        } else if (found) {
            routesFound++;
            if (!nearlyEqual(result.totalDistanceKm, slowKm)) {
                distanceMatches = false;
            }
            if (!pathIsConnected(g, result)) {
                pathsAreReal = false;
            }
        }

        double slowMin = slowShortest(g, from, to, true);
        found = router.dijkstra(from, to, result, BY_TIME);
        if (found != (slowMin >= 0)) {
            timeMatches = false;
        } else if (found && !nearlyEqual(result.totalTimeMin, slowMin)) {
            timeMatches = false;
        }
    }

    check(routesFound > 50, "enough routes were found to make the test meaningful");
    check(distanceMatches, "shortest distances match the slow version");
    check(timeMatches, "shortest times match the slow version");
    check(pathsAreReal, "every path follows real roads");
}

int main() {
    testTriangleAndMetrics();
    testSameNode();
    testOneWay();
    testUnreachable();
    testBlockedRoads();
    testBadInput();
    testReuseResult();
    testLineStopsEarly();
    testGrid();
    testAgainstSlowVersion();

    if (failures == 0) {
        cout << "test_dijkstra: all passed" << endl;
        return 0;
    }
    cout << "test_dijkstra: " << failures << " failed" << endl;
    return 1;
}
