#include <iostream>
#include <string>
#include "Graph.h"
#include "KDTree.h"
#include "Utils.h"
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

double randomBetween(long long& seed, double low, double high) {
    return low + (high - low) * nextRandom(seed, 1000000) / 1000000.0;
}

double slowNearestKm(const Graph& g, const int* nodes, int count, double lat, double lon) {
    double best = 1e18;
    for (int i = 0; i < count; i++) {
        const Node* n = g.getNode(nodes[i]);
        double d = Utils::haversineKm(lat, lon, n->lat, n->lon);
        if (d < best) {
            best = d;
        }
    }
    return best;
}

bool nearlyEqual(double a, double b) {
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    return diff < 0.001;
}

void testEmptyTree() {
    KDTree tree;
    check(tree.isEmpty(), "new tree is empty");
    check(tree.nearest(33.6, 73.0) == -1, "nothing to find in an empty tree");

    Graph g;
    tree.build(g);
    check(tree.isEmpty(), "tree built from an empty graph is empty");
    check(tree.nearest(33.6, 73.0) == -1, "still nothing to find");
}

void testSingleNode() {
    Graph g;
    g.addNode(1, 33.65, 73.05);
    KDTree tree;
    tree.build(g);
    check(!tree.isEmpty(), "tree has a node");

    double km = -1;
    check(tree.nearest(33.70, 73.10, &km) == 0, "the only node is the nearest");
    check(km > 7 && km < 8, "distance to it is a few kilometres");
}

void testSmallGrid() {
    Graph g;
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            g.addNode(100 + r * 5 + c, 33.60 + r * 0.01, 73.00 + c * 0.01);
        }
    }
    KDTree tree;
    tree.build(g);

    check(tree.nearest(33.60, 73.00) == 0, "corner node found at its own spot");
    check(tree.nearest(33.64, 73.04) == 24, "far corner found at its own spot");
    check(tree.nearest(33.621, 73.019) == 12, "point near the middle finds the middle node");
    check(tree.nearest(33.5, 72.9) == 0, "point outside the grid finds the closest corner");

    double km = -1;
    tree.nearest(33.62, 73.02, &km);
    check(km < 0.001, "exact position gives distance 0");
}

void testAgainstSlowSearch() {
    long long seed = 2025;
    int n = 5000;
    Graph g;
    for (int i = 0; i < n; i++) {
        g.addNode(1000 + i, randomBetween(seed, 33.60, 33.70), randomBetween(seed, 73.00, 73.12));
    }
    int* all = new int[n];
    for (int i = 0; i < n; i++) {
        all[i] = i;
    }

    KDTree tree;
    tree.build(g);
    bool allMatch = true;
    bool distanceMatches = true;
    for (int i = 0; i < 400; i++) {
        double lat = randomBetween(seed, 33.58, 33.72);
        double lon = randomBetween(seed, 72.98, 73.14);
        double km = 0;
        int found = tree.nearest(lat, lon, &km);
        double slow = slowNearestKm(g, all, n, lat, lon);
        if (found < 0 || !nearlyEqual(km, slow)) {
            allMatch = false;
        }
        const Node* node = g.getNode(found);
        if (!nearlyEqual(km, Utils::haversineKm(lat, lon, node->lat, node->lon))) {
            distanceMatches = false;
        }
    }
    check(allMatch, "400 searches match the slow search");
    check(distanceMatches, "the distance given is the distance to the node returned");
    delete[] all;
}

void testOnlyTheGivenNodes() {
    long long seed = 77;
    int n = 2000;
    Graph g;
    for (int i = 0; i < n; i++) {
        g.addNode(500 + i, randomBetween(seed, 33.60, 33.70), randomBetween(seed, 73.00, 73.12));
    }
    int count = 0;
    int* chosen = new int[n];
    for (int i = 0; i < n; i += 3) {
        chosen[count] = i;
        count++;
    }

    KDTree tree;
    tree.buildFrom(g, chosen, count);
    bool onlyChosen = true;
    bool allMatch = true;
    for (int i = 0; i < 300; i++) {
        double lat = randomBetween(seed, 33.58, 33.72);
        double lon = randomBetween(seed, 72.98, 73.14);
        double km = 0;
        int found = tree.nearest(lat, lon, &km);
        if (found % 3 != 0) {
            onlyChosen = false;
        }
        if (!nearlyEqual(km, slowNearestKm(g, chosen, count, lat, lon))) {
            allMatch = false;
        }
    }
    check(onlyChosen, "only nodes from the list are returned");
    check(allMatch, "searches match the slow search over the same list");
    delete[] chosen;
}

void testBuildTwice() {
    Graph g;
    g.addNode(1, 33.60, 73.00);
    g.addNode(2, 33.70, 73.10);
    KDTree tree;
    tree.build(g);
    check(tree.nearest(33.61, 73.01) == 0, "first build");

    int onlySecond[] = {1};
    tree.buildFrom(g, onlySecond, 1);
    check(tree.nearest(33.61, 73.01) == 1, "second build replaces the first");

    tree.buildFrom(g, onlySecond, 0);
    check(tree.isEmpty(), "building from nothing empties the tree");
}

void testSamePositionTwice() {
    Graph g;
    g.addNode(1, 33.65, 73.05);
    g.addNode(2, 33.65, 73.05);
    g.addNode(3, 33.70, 73.10);
    KDTree tree;
    tree.build(g);
    int found = tree.nearest(33.65, 73.05);
    check(found == 0 || found == 1, "one of the two nodes at the same spot is returned");
}

void testBigTree() {
    long long seed = 5;
    int n = 40000;
    Graph g;
    for (int i = 0; i < n; i++) {
        g.addNode(100000 + i, randomBetween(seed, 33.60, 33.70), randomBetween(seed, 73.00, 73.12));
    }
    KDTree tree;
    tree.build(g);
    int found = 0;
    for (int i = 0; i < 3000; i++) {
        if (tree.nearest(randomBetween(seed, 33.60, 33.70), randomBetween(seed, 73.00, 73.12)) >= 0) {
            found++;
        }
    }
    check(found == 3000, "3000 searches on 40000 nodes all found something");
}

int main() {
    testEmptyTree();
    testSingleNode();
    testSmallGrid();
    testAgainstSlowSearch();
    testOnlyTheGivenNodes();
    testBuildTwice();
    testSamePositionTwice();
    testBigTree();

    if (failures == 0) {
        cout << "test_kdtree: all passed" << endl;
        return 0;
    }
    cout << "test_kdtree: " << failures << " failed" << endl;
    return 1;
}
