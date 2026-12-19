#include <iostream>
#include <fstream>
#include <string>
#include "Navigator.h"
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

void writeWay(ofstream& out, int id, string highway, string name, int first, int count, int step, int base) {
    out << " <way id=\"" << id << "\">" << endl;
    for (int i = 0; i < count; i++) {
        out << "  <nd ref=\"" << base + first + i * step << "\"/>" << endl;
    }
    out << "  <tag k=\"highway\" v=\"" << highway << "\"/>" << endl;
    if (name != "") {
        out << "  <tag k=\"name\" v=\"" << name << "\"/>" << endl;
    }
    out << " </way>" << endl;
}

void writeTownMap(string fileName) {
    int size = 15;
    ofstream out(fileName.c_str());
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << endl;
    out << "<osm version=\"0.6\">" << endl;
    for (int r = 0; r < size; r++) {
        for (int c = 0; c < size; c++) {
            out << " <node id=\"" << 1000 + r * size + c << "\" lat=\"" << 33.60 + r * 0.001
                << "\" lon=\"" << 73.00 + c * 0.001 << "\"/>" << endl;
        }
    }
    for (int i = 0; i < 5; i++) {
        out << " <node id=\"" << 5000 + i << "\" lat=\"" << 33.70 + i * 0.001 << "\" lon=\"73.10\"/>" << endl;
    }
    out << " <node id=\"6000\" lat=\"33.6150\" lon=\"73.0140\"/>" << endl;
    out << " <node id=\"6001\" lat=\"33.6160\" lon=\"73.0140\"/>" << endl;

    int wayId = 1;
    for (int r = 0; r < size; r++) {
        writeWay(out, wayId, "residential", "Row " + to_string(r) + " Road", r * size, size, 1, 1000);
        wayId++;
    }
    for (int c = 0; c < size; c++) {
        writeWay(out, wayId, "secondary", "Column " + to_string(c) + " Avenue", c, size, size, 1000);
        wayId++;
    }
    writeWay(out, wayId, "residential", "Island Lane", 0, 5, 1, 5000);
    wayId++;
    out << " <way id=\"" << wayId << "\">" << endl;
    out << "  <nd ref=\"" << 1000 + 14 * size + 14 << "\"/>" << endl;
    out << "  <nd ref=\"6000\"/>" << endl;
    out << "  <nd ref=\"6001\"/>" << endl;
    out << "  <tag k=\"highway\" v=\"service\"/>" << endl;
    out << " </way>" << endl;
    out << "</osm>" << endl;
    out.close();
}

void testBeforeLoading() {
    Navigator navigator;
    PlaceMatch results[5];
    PathResult route;
    int node = 0;
    check(!navigator.isLoaded(), "not loaded at the start");
    check(navigator.getRouter() == nullptr, "no router before loading");
    check(navigator.getMainNetworkSize() == 0, "no main network");
    check(navigator.getPlaceCount() == 0, "no places");
    check(navigator.nearestNode(33.6, 73.0) == -1, "no nearest node");
    check(navigator.searchPlaces("a", 33.6, 73.0, results, 5) == 0, "search finds nothing");
    check(!navigator.findPlace("a", node), "find finds nothing");
    check(!navigator.route(0, 1, route), "no route");
}

void testLoading() {
    writeTownMap("test_navigator.osm");
    Navigator navigator;
    check(!navigator.loadMap("this_file_is_not_here.osm"), "a missing file cannot be loaded");
    check(!navigator.isLoaded(), "still not loaded");

    check(navigator.loadMap("test_navigator.osm"), "the town map loads");
    check(navigator.isLoaded(), "now loaded");
    check(navigator.getGraph().getNodeCount() == 232, "232 nodes");
    check(navigator.getMainNetworkSize() == 227, "the island is outside the main network");
    check(navigator.getPlaceCount() == 30, "15 rows and 15 columns can be searched");
    check(!navigator.loadMap("test_navigator.osm"), "loading a second time is refused");
}

void testSnappingAndSearch() {
    writeTownMap("test_navigator.osm");
    Navigator navigator;
    navigator.loadMap("test_navigator.osm");

    double km = -1;
    int node = navigator.nearestNode(33.605, 73.007, &km);
    check(node == 5 * 15 + 7, "point on the grid snaps to its own node");
    check(km < 0.001, "and the distance is 0");

    int islandSnap = navigator.nearestNode(33.70, 73.10);
    check(islandSnap >= 0 && (islandSnap < 225 || islandSnap > 229), "a point near the island snaps to the main network");

    PlaceMatch results[20];
    int n = navigator.searchPlaces("row 1", 33.60, 73.00, results, 20);
    check(n == 6, "row 1 and rows 10 to 14");
    check(results[0].name == "Row 1 Road", "closest is Row 1 Road");
    check(results[1].name == "Row 10 Road", "then Row 10 Road");

    int found = -1;
    check(navigator.findPlace("COLUMN 3 AVENUE", found) && found == 3, "Column 3 Avenue is node 3");
    check(!navigator.findPlace("Island Lane", found), "the island road cannot be searched");
    check(!navigator.findPlace("service", found), "a road without a name cannot be searched");
}

void testRouting() {
    writeTownMap("test_navigator.osm");
    Navigator navigator;
    navigator.loadMap("test_navigator.osm");

    int from = -1;
    int to = -1;
    navigator.findPlace("Row 2 Road", from);
    navigator.findPlace("Column 12 Avenue", to);
    check(from == 30 && to == 12, "the two places are nodes 30 and 12");

    PathResult route;
    check(navigator.route(from, to, route), "a route exists");
    check(route.nodeCount == 15, "14 segments");
    check(route.totalDistanceKm > 1.2 && route.totalDistanceKm < 1.7, "about one and a half km");

    RouteStep steps[50];
    int count = navigator.getRouteSteps(route, steps, 50);
    check(count >= 2, "the route uses at least two roads");
    double sum = 0;
    for (int i = 0; i < count; i++) {
        sum += steps[i].km;
    }
    check(nearlyEqual(sum, route.totalDistanceKm), "the steps add up to the total distance");

    check(navigator.getRouter() != nullptr, "the router can be reached");
    check(navigator.getRouter()->shortestDistanceKm(from, to) > 1.2, "the router gives the same kind of distance");
    check(!navigator.route(-1, 5, route), "bad start node");
    check(!navigator.route(0, 9999, route), "bad end node");

    PathResult byTime;
    check(navigator.route(from, to, byTime, BY_TIME), "a route by time exists");
    check(byTime.totalTimeMin > 0, "it takes some time");
}

void testClosingRoads() {
    writeTownMap("test_navigator.osm");
    Navigator navigator;
    navigator.loadMap("test_navigator.osm");

    int start = 7 * 15;
    int end = 7 * 15 + 14;
    PathResult before;
    PathResult during;
    PathResult after;
    check(navigator.route(start, end, before), "route along row 7");

    int changed = navigator.setRoadsClosed("row 7 road", true);
    check(changed == 28, "28 directed edges belong to row 7");
    check(navigator.route(start, end, during), "there is still a route");
    check(during.totalDistanceKm > before.totalDistanceKm + 0.15, "the detour is longer");

    check(navigator.setRoadsClosed("ROW 7 ROAD", false) == 28, "closing and opening ignore the case");
    check(navigator.route(start, end, after), "route after reopening");
    check(nearlyEqual(after.totalDistanceKm, before.totalDistanceKm), "same distance as before");

    check(navigator.setRoadsClosed("no such road", true) == 0, "an unknown road changes nothing");
}

int main() {
    testBeforeLoading();
    testLoading();
    testSnappingAndSearch();
    testRouting();
    testClosingRoads();

    if (failures == 0) {
        cout << "test_navigator: all passed" << endl;
        return 0;
    }
    cout << "test_navigator: " << failures << " failed" << endl;
    return 1;
}
