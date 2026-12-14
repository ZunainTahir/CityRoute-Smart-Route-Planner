#include <iostream>
#include <string>
#include "Graph.h"
#include "MainNetwork.h"
#include "PlaceBook.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void buildTown(Graph& g) {
    for (int i = 0; i < 6; i++) {
        g.addNode(100 + i, 33.60 + i * 0.01, 73.00);
    }
    g.addEdge(0, 1, 1, 1, "Murree Road", false);
    g.addEdge(1, 2, 1, 1, "Mall Road", false);
    g.addEdge(2, 3, 1, 1, "Jinnah Avenue", false);
    g.addEdge(3, 4, 1, 1, "Saddar Road", false);
    g.addEdge(4, 5, 1, 1, "residential", false);
    g.addEdge(5, 0, 1, 1, "MURREE ROAD", false);

    g.addNode(200, 33.80, 73.10);
    g.addNode(201, 33.81, 73.10);
    g.addEdge(6, 7, 1, 1, "Island Street", false);

    g.addNode(300, 33.70, 73.05);
    g.addEdge(0, 8, 1, 1, "Dead End Lane", true);
}

void testBuildAndFind() {
    Graph g;
    buildTown(g);
    MainNetwork network(g);
    PlaceBook book;
    book.build(g, network);

    check(book.getPlaceCount() == 4, "four roads in the main network have a real name");

    int node = -1;
    check(book.findPlace("Murree Road", node), "find Murree Road");
    check(node == 0 || node == 5, "Murree Road is represented by one of its nodes");
    check(book.findPlace("murree road", node), "find ignores case");
    check(book.findPlace("MALL ROAD", node) && node == 1, "Mall Road is represented by node 1");
    check(!book.findPlace("residential", node), "a road without a name is not a place");
    check(!book.findPlace("Island Street", node), "a road outside the main network is not a place");
    check(!book.findPlace("Dead End Lane", node), "a one-way dead end is not a place");
    check(!book.findPlace("Nowhere Road", node), "unknown road");
    check(!book.findPlace("", node), "empty name");
}

void testSearchIsRankedByDistance() {
    Graph g;
    buildTown(g);
    MainNetwork network(g);
    PlaceBook book;
    book.build(g, network);

    PlaceMatch results[10];
    int n = book.search("m", 33.60, 73.00, results, 10);
    check(n == 2, "two names start with m");
    check(results[0].name == "Murree Road", "Murree Road is closest to the first node");
    check(results[1].name == "Mall Road", "Mall Road is next");
    check(results[0].distanceKm < results[1].distanceKm, "distances grow");

    n = book.search("m", 33.61, 73.00, results, 10);
    check(n == 2 && results[0].name == "Mall Road", "from the second node Mall Road comes first");

    n = book.search("", 33.64, 73.00, results, 10);
    check(n == 4, "empty prefix lists every place");
    check(results[0].name == "Saddar Road", "Saddar Road is closest to the fifth node");
    for (int i = 1; i < n; i++) {
        check(results[i - 1].distanceKm <= results[i].distanceKm, "list is sorted by distance");
    }

    check(book.search("m", 33.6, 73.0, results, 1) == 1, "limit 1");
    check(book.search("m", 33.6, 73.0, results, 0) == 0, "limit 0");
    check(book.search("zzz", 33.6, 73.0, results, 10) == 0, "no match");
}

void testNamesKeepTheirCapitals() {
    Graph g;
    buildTown(g);
    MainNetwork network(g);
    PlaceBook book;
    book.build(g, network);

    PlaceMatch results[10];
    book.search("jin", 33.6, 73.0, results, 10);
    check(results[0].name == "Jinnah Avenue", "the name is shown as it was written");
    check(book.getPlaceName(0).length() > 0, "getPlaceName works");
    check(book.getPlaceName(-1) == "" && book.getPlaceName(99) == "", "bad index gives an empty name");
    check(book.getPlaceNode(-1) == -1, "bad index gives node -1");
}

void testBuildTwice() {
    Graph g;
    buildTown(g);
    MainNetwork network(g);
    PlaceBook book;
    book.build(g, network);
    book.build(g, network);
    check(book.getPlaceCount() == 4, "building again does not add places twice");
}

void testEmptyBook() {
    PlaceBook book;
    PlaceMatch results[5];
    int node = 0;
    check(book.getPlaceCount() == 0, "no places before build");
    check(book.search("a", 0, 0, results, 5) == 0, "search before build finds nothing");
    check(!book.findPlace("a", node), "find before build finds nothing");

    Graph g;
    MainNetwork network(g);
    book.build(g, network);
    check(book.getPlaceCount() == 0, "empty graph has no places");
}

void testManyPlaces() {
    Graph g;
    int n = 600;
    for (int i = 0; i < n; i++) {
        g.addNode(1000 + i, 33.0 + i * 0.0001, 73.0);
    }
    for (int i = 0; i < n; i++) {
        g.addEdge(i, (i + 1) % n, 0.01, 0.01, "Street " + to_string(i), false);
    }
    MainNetwork network(g);
    PlaceBook book;
    book.build(g, network);
    check(book.getPlaceCount() == n, "600 places are stored");

    PlaceMatch results[5];
    check(book.search("street 5", 33.0, 73.0, results, 5) == 5, "search returns the best five");
    int node = 0;
    check(book.findPlace("street 599", node), "the last place is found");
}

int main() {
    testBuildAndFind();
    testSearchIsRankedByDistance();
    testNamesKeepTheirCapitals();
    testBuildTwice();
    testEmptyBook();
    testManyPlaces();

    if (failures == 0) {
        cout << "test_place_book: all passed" << endl;
        return 0;
    }
    cout << "test_place_book: " << failures << " failed" << endl;
    return 1;
}
