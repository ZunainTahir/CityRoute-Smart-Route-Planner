#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include "Graph.h"
#include "OSMParser.h"
#include "MainNetwork.h"
#include "KDTree.h"
#include "Router.h"
#include "MergeSort.h"
#include "Utils.h"
using namespace std;

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

double randomBetween(long long& seed, double low, double high) {
    return low + (high - low) * nextRandom(seed, 1000000) / 1000000.0;
}

double elapsedMs(clock_t start) {
    return (clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

bool nearlyEqual(double a, double b, double allowed) {
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    return diff <= allowed;
}

void printText(string text, int width) {
    cout << text;
    for (int i = text.length(); i < width; i++) {
        cout << ' ';
    }
}

void printNumber(double value, int width) {
    cout.width(width);
    cout << value;
}

void printTitle(string title, string firstName, string secondName, bool withRatio = true) {
    cout << endl << title << endl;
    printText("Test", 40);
    cout.width(10);
    cout << "Size";
    cout.width(14);
    cout << firstName;
    cout.width(14);
    cout << secondName;
    if (withRatio) {
        cout.width(14);
        cout << "First/Second";
    }
    cout << endl;
}

void printRow(string name, long long size, double first, double second, ofstream& csv, bool withRatio = true) {
    double ratio = 0;
    if (second > 0) {
        ratio = first / second;
    }
    printText(name, 40);
    cout.width(10);
    cout << size;
    printNumber(first, 14);
    printNumber(second, 14);
    if (withRatio) {
        printNumber(ratio, 14);
    }
    cout << endl;

    if (csv.is_open()) {
        csv << name << "," << size << "," << first << "," << second << ",";
        if (withRatio) {
            csv << ratio;
        }
        csv << endl;
    }
}

void realMapTests(string fileName, ofstream& csv) {
    Graph graph;
    OSMParser parser;
    if (parser.loadMap(fileName, graph) < 0) {
        cout << "Could not open " << fileName << ", skipping the real map tests" << endl;
        return;
    }
    MainNetwork network(graph);
    int count = network.size();
    if (count < 2) {
        cout << "The map has no main road network, skipping the real map tests" << endl;
        return;
    }

    int* inside = new int[count];
    int filled = 0;
    double minLat = 90;
    double maxLat = -90;
    double minLon = 180;
    double maxLon = -180;
    for (int i = 0; i < graph.getNodeCount(); i++) {
        if (network.contains(i)) {
            inside[filled] = i;
            filled++;
            const Node* n = graph.getNode(i);
            if (n->lat < minLat) minLat = n->lat;
            if (n->lat > maxLat) maxLat = n->lat;
            if (n->lon < minLon) minLon = n->lon;
            if (n->lon > maxLon) maxLon = n->lon;
        }
    }

    cout << endl << "Real map: " << fileName << " with " << graph.getNodeCount() << " nodes, "
         << count << " of them in the main road network" << endl;

    Router router(graph);
    long long seed = 12345;
    int pairs = 200;
    int* froms = new int[pairs];
    int* tos = new int[pairs];
    for (int p = 0; p < pairs; p++) {
        froms[p] = inside[nextRandom(seed, count)];
        tos[p] = inside[nextRandom(seed, count)];
    }

    printTitle("Dijkstra (first) against A* (second), 200 random routes", "Dijkstra", "A*");
    PathResult result;
    double* slowKm = new double[pairs];
    double* slowMin = new double[pairs];
    long long slowSettled = 0;
    long long fastSettled = 0;
    bool sameResults = true;

    clock_t start = clock();
    for (int p = 0; p < pairs; p++) {
        router.dijkstra(froms[p], tos[p], result, BY_DISTANCE);
        slowKm[p] = result.totalDistanceKm;
        slowSettled += result.nodesVisited;
    }
    double dijkstraMs = elapsedMs(start);

    start = clock();
    for (int p = 0; p < pairs; p++) {
        router.aStar(froms[p], tos[p], result, BY_DISTANCE);
        fastSettled += result.nodesVisited;
        if (!nearlyEqual(result.totalDistanceKm, slowKm[p], 0.000001)) {
            sameResults = false;
        }
    }
    double aStarMs = elapsedMs(start);
    printRow("Milliseconds per route, by distance", pairs, dijkstraMs / pairs, aStarMs / pairs, csv);
    printRow("Nodes settled per route, by distance", pairs, (double)slowSettled / pairs, (double)fastSettled / pairs, csv);

    slowSettled = 0;
    fastSettled = 0;
    start = clock();
    for (int p = 0; p < pairs; p++) {
        router.dijkstra(froms[p], tos[p], result, BY_TIME);
        slowMin[p] = result.totalTimeMin;
        slowSettled += result.nodesVisited;
    }
    dijkstraMs = elapsedMs(start);
    start = clock();
    for (int p = 0; p < pairs; p++) {
        router.aStar(froms[p], tos[p], result, BY_TIME);
        fastSettled += result.nodesVisited;
        if (!nearlyEqual(result.totalTimeMin, slowMin[p], 0.000001)) {
            sameResults = false;
        }
    }
    aStarMs = elapsedMs(start);
    printRow("Milliseconds per route, by time", pairs, dijkstraMs / pairs, aStarMs / pairs, csv);
    printRow("Nodes settled per route, by time", pairs, (double)slowSettled / pairs, (double)fastSettled / pairs, csv);
    if (sameResults) {
        cout << "Both algorithms found the same distance and time for every route" << endl;
    } else {
        cout << "WARNING: Dijkstra and A* disagreed on some route" << endl;
    }

    printTitle("Nearest node: plain scan (first) against KD-tree (second)", "Scan us", "KD-tree us");
    KDTree tree;
    tree.buildFrom(graph, inside, count);
    int scanQueries = 300;
    int treeQueries = 20000;
    double* lats = new double[treeQueries];
    double* lons = new double[treeQueries];
    for (int q = 0; q < treeQueries; q++) {
        lats[q] = randomBetween(seed, minLat, maxLat);
        lons[q] = randomBetween(seed, minLon, maxLon);
    }

    double* scanKm = new double[scanQueries];
    start = clock();
    for (int q = 0; q < scanQueries; q++) {
        double best = 1e18;
        for (int i = 0; i < count; i++) {
            const Node* n = graph.getNode(inside[i]);
            double d = Utils::haversineKm(lats[q], lons[q], n->lat, n->lon);
            if (d < best) {
                best = d;
            }
        }
        scanKm[q] = best;
    }
    double scanMs = elapsedMs(start);

    bool sameNearest = true;
    double km = 0;
    start = clock();
    for (int q = 0; q < treeQueries; q++) {
        tree.nearest(lats[q], lons[q], &km);
        if (q < scanQueries && !nearlyEqual(km, scanKm[q], 0.001)) {
            sameNearest = false;
        }
    }
    double treeMs = elapsedMs(start);
    printRow("Microseconds per query", count, scanMs * 1000.0 / scanQueries, treeMs * 1000.0 / treeQueries, csv);
    if (sameNearest) {
        cout << "The KD-tree found the same nearest distance as the plain scan every time" << endl;
    } else {
        cout << "WARNING: the KD-tree and the plain scan disagreed" << endl;
    }

    delete[] inside;
    delete[] froms;
    delete[] tos;
    delete[] slowKm;
    delete[] slowMin;
    delete[] lats;
    delete[] lons;
    delete[] scanKm;
}

void buildGrid(Graph& graph, int size) {
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            graph.addNode(1000 + r * size + c, 33.0 + r * 0.0005, 73.0 + c * 0.0005);
        }
    }
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            int here = r * size + c;
            const Node* a = graph.getNode(here);
            if (c + 1 < size) {
                const Node* b = graph.getNode(here + 1);
                double km = Utils::haversineKm(a->lat, a->lon, b->lat, b->lon);
                graph.addEdge(here, here + 1, km, km / 30 * 60, "grid road", false);
            }
            if (r + 1 < size) {
                const Node* b = graph.getNode(here + size);
                double km = Utils::haversineKm(a->lat, a->lon, b->lat, b->lon);
                graph.addEdge(here, here + size, km, km / 30 * 60, "grid road", false);
            }
        }
    }
}

void gridScalingTests(ofstream& csv) {
    printTitle("Routing time as the map grows (corner to corner)", "Dijkstra ms", "A* ms");
    int sizes[] = {100, 150, 200, 250, 300};
    for (int s = 0; s < 5; s++) {
        Graph graph;
        buildGrid(graph, sizes[s]);
        Router router(graph);
        PathResult result;
        int last = sizes[s] * sizes[s] - 1;
        int repeats = 3;

        clock_t start = clock();
        for (int r = 0; r < repeats; r++) {
            router.dijkstra(0, last, result);
        }
        double dijkstraMs = elapsedMs(start) / repeats;
        int dijkstraSettled = result.nodesVisited;

        start = clock();
        for (int r = 0; r < repeats; r++) {
            router.aStar(0, last, result);
        }
        double aStarMs = elapsedMs(start) / repeats;
        int aStarSettled = result.nodesVisited;

        printRow("Grid routing time", graph.getNodeCount(), dijkstraMs, aStarMs, csv);
        printRow("Grid nodes settled", graph.getNodeCount(), dijkstraSettled, aStarSettled, csv);
    }
}

void nearestScalingTests(ofstream& csv) {
    printTitle("Nearest node as the number of nodes grows", "Scan us", "KD-tree us");
    int sizes[] = {10000, 20000, 40000, 80000, 160000};
    double buildTimes[5];
    for (int s = 0; s < 5; s++) {
        long long seed = 99;
        int n = sizes[s];
        Graph graph;
        for (int i = 0; i < n; i++) {
            graph.addNode(1000 + i, randomBetween(seed, 33.0, 33.2), randomBetween(seed, 73.0, 73.2));
        }

        clock_t start = clock();
        KDTree tree;
        tree.build(graph);
        double buildMs = elapsedMs(start);

        int treeQueries = 5000;
        start = clock();
        for (int q = 0; q < treeQueries; q++) {
            tree.nearest(randomBetween(seed, 33.0, 33.2), randomBetween(seed, 73.0, 73.2));
        }
        double treeMs = elapsedMs(start);

        int scanQueries = 100;
        start = clock();
        for (int q = 0; q < scanQueries; q++) {
            double lat = randomBetween(seed, 33.0, 33.2);
            double lon = randomBetween(seed, 73.0, 73.2);
            double best = 1e18;
            for (int i = 0; i < n; i++) {
                const Node* node = graph.getNode(i);
                double d = Utils::haversineKm(lat, lon, node->lat, node->lon);
                if (d < best) {
                    best = d;
                }
            }
        }
        double scanMs = elapsedMs(start);
        printRow("Microseconds per query", n, scanMs * 1000.0 / scanQueries, treeMs * 1000.0 / treeQueries, csv);
        buildTimes[s] = buildMs;
    }

    printTitle("KD-tree build time", "Total ms", "Ms per 1000", false);
    for (int s = 0; s < 5; s++) {
        printRow("Building the tree", sizes[s], buildTimes[s], buildTimes[s] * 1000.0 / sizes[s], csv, false);
    }
}

void insertionSortItems(SortItem* items, int count) {
    for (int i = 1; i < count; i++) {
        SortItem current = items[i];
        int j = i - 1;
        while (j >= 0 && items[j].key > current.key) {
            items[j + 1] = items[j];
            j--;
        }
        items[j + 1] = current;
    }
}

void sortTests(ofstream& csv) {
    printTitle("Sorting random numbers: insertion sort (first) against merge sort (second)", "Insertion ms", "Merge ms");
    int sizes[] = {2000, 4000, 8000, 16000, 32000};
    for (int s = 0; s < 5; s++) {
        long long seed = 5;
        int n = sizes[s];
        SortItem* first = new SortItem[n];
        SortItem* second = new SortItem[n];
        for (int i = 0; i < n; i++) {
            first[i].key = nextRandom(seed, 1000000);
            first[i].id = i;
            second[i] = first[i];
        }

        clock_t start = clock();
        insertionSortItems(first, n);
        double insertionMs = elapsedMs(start);

        start = clock();
        mergeSortItems(second, n);
        double mergeMs = elapsedMs(start);

        bool same = true;
        for (int i = 0; i < n; i++) {
            if (first[i].key != second[i].key) {
                same = false;
            }
        }
        printRow(same ? "Sort time" : "Sort time (DIFFERENT RESULTS)", n, insertionMs, mergeMs, csv);
        delete[] first;
        delete[] second;
    }
}

int main(int argc, char* argv[]) {
    string fileName = "data/sample.osm";
    if (argc > 1) {
        fileName = argv[1];
    }

    ofstream csv("docs/routing_benchmark.csv");
    if (csv.is_open()) {
        csv << "test,size,first,second,first_over_second" << endl;
    } else {
        cout << "Could not save docs/routing_benchmark.csv, the tables are only printed" << endl;
    }

    cout.setf(ios::fixed);
    cout.precision(3);
    cout << "CityRoute benchmarks, lower is better" << endl;

    realMapTests(fileName, csv);
    gridScalingTests(csv);
    nearestScalingTests(csv);
    sortTests(csv);

    csv.close();
    return 0;
}
