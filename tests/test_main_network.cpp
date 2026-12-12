#include <iostream>
#include <string>
#include "Graph.h"
#include "MainNetwork.h"
#include "Router.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

void addNodes(Graph& g, int count) {
    for (int i = 0; i < count; i++) {
        g.addNode(100 + i, i * 0.001, 0);
    }
}

void testRingWithExtras() {
    Graph g;
    addNodes(g, 12);
    for (int i = 0; i < 6; i++) {
        g.addEdge(i, (i + 1) % 6, 1, 1, "ring", false);
    }
    g.addEdge(0, 6, 1, 1, "dead end", true);
    g.addEdge(7, 1, 1, 1, "entry only", true);
    g.addEdge(8, 9, 1, 1, "island", false);
    g.addEdge(9, 10, 1, 1, "island", false);

    MainNetwork network(g);
    check(network.size() == 6, "only the ring is the main network");
    check(network.getHub() == 0, "node 0 has the most roads");
    check(network.firstNode() == 0 && network.lastNode() == 5, "first and last node of the ring");
    for (int i = 0; i < 6; i++) {
        check(network.contains(i), "ring node is inside");
    }
    check(!network.contains(6), "one-way dead end is outside");
    check(!network.contains(7), "one-way entry is outside");
    check(!network.contains(8) && !network.contains(9) && !network.contains(10), "separate island is outside");
    check(!network.contains(11), "isolated node is outside");
    check(!network.contains(-1) && !network.contains(12), "bad indexes are outside");
}

void testEverythingConnected() {
    Graph g;
    addNodes(g, 5);
    for (int i = 0; i < 5; i++) {
        g.addEdge(i, (i + 1) % 5, 1, 1, "ring", false);
    }
    MainNetwork network(g);
    check(network.size() == 5, "all five nodes are inside");
    check(network.firstNode() == 0 && network.lastNode() == 4, "first and last");
}

void testBiggerPieceWins() {
    Graph g;
    addNodes(g, 10);
    g.addEdge(0, 1, 1, 1, "small", false);
    g.addEdge(2, 3, 1, 1, "big", false);
    g.addEdge(3, 4, 1, 1, "big", false);
    g.addEdge(4, 5, 1, 1, "big", false);
    g.addEdge(5, 6, 1, 1, "big", false);

    MainNetwork network(g);
    check(network.size() == 5, "the five node piece wins");
    check(network.firstNode() == 2 && network.lastNode() == 6, "range of the big piece");
    check(!network.contains(0) && !network.contains(1), "small piece is outside");
}

void testEmptyAndTiny() {
    Graph empty;
    MainNetwork none(empty);
    check(none.size() == 0, "empty graph has no network");
    check(none.getHub() == -1, "no hub");
    check(none.firstNode() == -1 && none.lastNode() == -1, "no first or last node");
    check(!none.contains(0), "nothing is inside");

    Graph single;
    single.addNode(1, 0, 0);
    MainNetwork one(single);
    check(one.size() == 1 && one.contains(0), "a single node is its own network");
}

void testAgainstRouter() {
    long long seed = 99;
    int n = 400;
    Graph g;
    addNodes(g, n);
    for (int i = 0; i < 700; i++) {
        bool oneWay = nextRandom(seed, 4) == 0;
        g.addEdge(nextRandom(seed, n), nextRandom(seed, n), 1 + nextRandom(seed, 20), 1, "road", oneWay);
    }

    MainNetwork network(g);
    Router router(g);
    int hub = network.getHub();
    check(hub >= 0 && network.contains(hub), "the hub is inside its own network");

    bool allMatch = true;
    int insideCount = 0;
    for (int i = 0; i < n; i++) {
        bool both = router.isConnected(hub, i) && router.isConnected(i, hub);
        if (both != network.contains(i)) {
            allMatch = false;
        }
        if (both) {
            insideCount++;
        }
    }
    check(allMatch, "inside means the hub can reach the node and the node can reach the hub");
    check(insideCount == network.size(), "size matches the number of inside nodes");
    check(network.size() > 20, "the random graph has a real network");

    bool everyPairWorks = true;
    PathResult result;
    for (int i = 0; i < 200; i++) {
        int a = nextRandom(seed, n);
        int b = nextRandom(seed, n);
        if (network.contains(a) && network.contains(b)) {
            if (!router.dijkstra(a, b, result)) {
                everyPairWorks = false;
            }
        }
    }
    check(everyPairWorks, "any two nodes inside the network have a route");
}

int main() {
    testRingWithExtras();
    testEverythingConnected();
    testBiggerPieceWins();
    testEmptyAndTiny();
    testAgainstRouter();

    if (failures == 0) {
        cout << "test_main_network: all passed" << endl;
        return 0;
    }
    cout << "test_main_network: " << failures << " failed" << endl;
    return 1;
}
