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

int slowHops(const Graph& g, int source, int destination) {
    int n = g.getNodeCount();
    int* hops = new int[n];
    int* queue = new int[n];
    for (int i = 0; i < n; i++) {
        hops[i] = -1;
    }
    int head = 0;
    int tail = 0;
    hops[source] = 0;
    queue[tail] = source;
    tail++;
    while (head < tail) {
        int current = queue[head];
        head++;
        EdgeNode* p = g.getNeighbors(current)->getHead();
        while (p != nullptr) {
            if (!p->data.blocked && hops[p->data.to] == -1) {
                hops[p->data.to] = hops[current] + 1;
                queue[tail] = p->data.to;
                tail++;
            }
            p = p->next;
        }
    }
    int answer = hops[destination];
    delete[] hops;
    delete[] queue;
    return answer;
}

void buildRandomGraph(Graph& g, long long& seed, int n, int edges) {
    for (int i = 0; i < n; i++) {
        g.addNode(5000 + i, i * 0.001, 0);
    }
    for (int i = 0; i < edges; i++) {
        int from = nextRandom(seed, n);
        int to = nextRandom(seed, n);
        double km = 1 + nextRandom(seed, 50);
        double minutes = 1 + nextRandom(seed, 50);
        bool oneWay = nextRandom(seed, 4) == 0;
        g.addEdge(from, to, km, minutes, "road", oneWay);
    }
    for (int i = 0; i < n / 10; i++) {
        g.setEdgeBlocked(nextRandom(seed, n), nextRandom(seed, n), true);
    }
}

void testFewestRoadsNotShortest() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 1, 1);
    g.addEdge(a, b, 1, 2, "AB", false);
    g.addEdge(b, c, 1, 2, "BC", false);
    g.addEdge(a, c, 5, 3, "AC", false);

    Router router(g);
    PathResult fewest;
    check(router.bfs(a, c, fewest), "bfs finds a route");
    check(fewest.nodeCount == 2, "bfs takes the single long road");
    check(fewest.nodes[0] == a && fewest.nodes[1] == c, "bfs path is a to c");
    check(nearlyEqual(fewest.totalDistanceKm, 5), "bfs route is 5 km");
    check(nearlyEqual(fewest.totalTimeMin, 3), "bfs route takes 3 min");

    PathResult shortest;
    router.dijkstra(a, c, shortest);
    check(shortest.nodeCount == 3, "dijkstra takes two short roads instead");
}

void testBfsEdgeCases() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 0, 2);
    int d = g.addNode(4, 9, 9);
    g.addEdge(a, b, 1, 1, "oneway", true);
    g.addEdge(b, c, 1, 1, "twoway", false);

    Router router(g);
    PathResult result;
    check(router.bfs(a, a, result) && result.nodeCount == 1, "bfs from a node to itself");
    check(router.bfs(a, c, result) && result.nodeCount == 3, "bfs along the roads");
    check(!router.bfs(c, a, result), "bfs cannot go against a one-way road");
    check(result.nodeCount == 0 && result.nodes == nullptr, "failed bfs leaves an empty result");
    check(!router.bfs(a, d, result), "bfs cannot reach a separate node");
    check(!router.bfs(-1, 1, result), "bfs negative source");
    check(!router.bfs(0, 9, result), "bfs destination too big");

    g.setEdgeBlocked(b, c, true);
    check(!router.bfs(a, c, result), "bfs respects a closed road");
    g.setEdgeBlocked(b, c, false);
    check(router.bfs(a, c, result), "bfs uses the reopened road");
}

void testBfsStopsEarly() {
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
    check(router.bfs(0, 5, result), "bfs along the line");
    check(result.nodesVisited == 6, "bfs stops at the target");
    check(nearlyEqual(result.totalDistanceKm, 5), "5 km along the line");
}

void testBfsAgainstSlowVersion() {
    long long seed = 777;
    Graph g;
    buildRandomGraph(g, seed, 300, 700);
    Router router(g);
    PathResult result;
    bool hopsMatch = true;
    bool pathsAreReal = true;
    int found = 0;

    for (int i = 0; i < 300; i++) {
        int from = nextRandom(seed, 300);
        int to = nextRandom(seed, 300);
        int hops = slowHops(g, from, to);
        bool ok = router.bfs(from, to, result);
        if (ok != (hops >= 0)) {
            hopsMatch = false;
        } else if (ok) {
            found++;
            if (result.nodeCount - 1 != hops) {
                hopsMatch = false;
            }
            if (!pathIsConnected(g, result)) {
                pathsAreReal = false;
            }
        }
    }
    check(found > 50, "enough routes were found to make the test meaningful");
    check(hopsMatch, "bfs gives the same number of roads as the slow version");
    check(pathsAreReal, "bfs paths follow real roads");
}

void testIsConnectedBasics() {
    Graph g;
    int a = g.addNode(1, 0, 0);
    int b = g.addNode(2, 0, 1);
    int c = g.addNode(3, 0, 2);
    int d = g.addNode(4, 9, 9);
    g.addEdge(a, b, 1, 1, "oneway", true);
    g.addEdge(b, c, 1, 1, "twoway", false);

    Router router(g);
    check(router.isConnected(a, a), "a node is connected to itself");
    check(router.isConnected(a, c), "a can reach c");
    check(!router.isConnected(c, a), "c cannot reach a");
    check(!router.isConnected(a, d), "a cannot reach the separate node");
    check(!router.isConnected(-1, 0), "negative index");
    check(!router.isConnected(0, 10), "index too big");

    g.setEdgeBlocked(b, c, true);
    check(!router.isConnected(a, c), "closed road breaks the connection");
}

void testIsConnectedAgainstDijkstra() {
    long long seed = 4242;
    Graph g;
    buildRandomGraph(g, seed, 300, 600);
    Router router(g);
    PathResult result;
    bool allMatch = true;
    int reachable = 0;

    for (int i = 0; i < 400; i++) {
        int from = nextRandom(seed, 300);
        int to = nextRandom(seed, 300);
        bool byDfs = router.isConnected(from, to);
        bool byDijkstra = router.dijkstra(from, to, result);
        if (byDfs != byDijkstra) {
            allMatch = false;
        }
        if (byDfs) {
            reachable++;
        }
    }
    check(reachable > 40 && reachable < 400, "the test has both reachable and unreachable pairs");
    check(allMatch, "dfs and dijkstra agree about every pair");
}

void testLongChain() {
    Graph g;
    int n = 100000;
    for (int i = 0; i < n; i++) {
        g.addNode(1000 + i, 0, i * 0.00001);
    }
    for (int i = 0; i + 1 < n; i++) {
        g.addEdge(i, i + 1, 0.01, 0.02, "chain", false);
    }

    Router router(g);
    PathResult result;
    check(router.isConnected(0, n - 1), "dfs crosses a chain of 100000 nodes");
    check(router.isConnected(n - 1, 0), "and back");
    check(router.bfs(0, n - 1, result), "bfs crosses the chain");
    check(result.nodeCount == n, "bfs path has every node");
    check(result.nodes[0] == 0 && result.nodes[n - 1] == n - 1, "bfs path starts and ends right");
}

int main() {
    testFewestRoadsNotShortest();
    testBfsEdgeCases();
    testBfsStopsEarly();
    testBfsAgainstSlowVersion();
    testIsConnectedBasics();
    testIsConnectedAgainstDijkstra();
    testLongChain();

    if (failures == 0) {
        cout << "test_bfs_dfs: all passed" << endl;
        return 0;
    }
    cout << "test_bfs_dfs: " << failures << " failed" << endl;
    return 1;
}
