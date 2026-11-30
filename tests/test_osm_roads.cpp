#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include "Graph.h"
#include "OSMParser.h"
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

const Edge* findEdge(const Graph& g, int from, int to) {
    EdgeNode* p = g.getNeighbors(from)->getHead();
    while (p != nullptr) {
        if (p->data.to == to) {
            return &p->data;
        }
        p = p->next;
    }
    return nullptr;
}

void writeNode(ofstream& out, int id, double lat, double lon) {
    out << " <node id=\"" << id << "\" lat=\"" << lat << "\" lon=\"" << lon << "\"/>" << endl;
}

void writeWayStart(ofstream& out, int id) {
    out << " <way id=\"" << id << "\">" << endl;
}

void writeRef(ofstream& out, int ref) {
    out << "  <nd ref=\"" << ref << "\"/>" << endl;
}

void writeTag(ofstream& out, string key, string value) {
    out << "  <tag k=\"" << key << "\" v=\"" << value << "\"/>" << endl;
}

void writeWayEnd(ofstream& out) {
    out << " </way>" << endl;
}

void writeSampleMap(string fileName) {
    ofstream out(fileName.c_str());
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << endl;
    out << "<osm version=\"0.6\">" << endl;
    writeNode(out, 1, 33.68, 73.04);
    writeNode(out, 2, 33.68, 73.05);
    writeNode(out, 3, 33.69, 73.05);
    writeNode(out, 4, 33.69, 73.04);
    writeNode(out, 5, 33.70, 73.04);
    writeNode(out, 6, 33.695, 73.045);
    writeNode(out, 7, 33.71, 73.06);

    writeWayStart(out, 100);
    writeRef(out, 1);
    writeRef(out, 2);
    writeRef(out, 3);
    writeTag(out, "highway", "residential");
    writeTag(out, "name", "Street A");
    writeWayEnd(out);

    writeWayStart(out, 101);
    writeRef(out, 3);
    writeRef(out, 4);
    writeTag(out, "highway", "primary");
    writeTag(out, "oneway", "yes");
    writeTag(out, "name", "Main Boulevard");
    writeWayEnd(out);

    writeWayStart(out, 102);
    writeRef(out, 4);
    writeRef(out, 1);
    writeTag(out, "highway", "secondary");
    writeTag(out, "oneway", "-1");
    writeTag(out, "name", "Back Road");
    writeWayEnd(out);

    writeWayStart(out, 103);
    writeRef(out, 4);
    writeRef(out, 5);
    writeTag(out, "highway", "footway");
    writeWayEnd(out);

    writeWayStart(out, 104);
    writeRef(out, 2);
    writeRef(out, 4);
    writeTag(out, "highway", "motorway");
    writeWayEnd(out);

    writeWayStart(out, 105);
    writeRef(out, 1);
    writeRef(out, 99);
    writeTag(out, "highway", "service");
    writeWayEnd(out);

    writeWayStart(out, 106);
    writeRef(out, 1);
    writeRef(out, 2);
    writeRef(out, 3);
    writeRef(out, 4);
    writeTag(out, "building", "yes");
    writeWayEnd(out);

    out << "</osm>" << endl;
    out.close();
}

void testNodesAndCounts() {
    writeSampleMap("test_map.osm");
    Graph graph;
    OSMParser parser;
    int segments = parser.loadMap("test_map.osm", graph);

    check(segments == 5, "five road segments");
    check(graph.getNodeCount() == 4, "only the four road nodes are loaded");
    check(graph.getEdgeCount() == 7, "seven directed edges");
    check(graph.indexOfOsmId(5) == -1, "node on a footway only is not loaded");
    check(graph.indexOfOsmId(6) == -1, "node that is not on any way is not loaded");
    check(graph.indexOfOsmId(7) == -1, "unused node is not loaded");
    remove("test_map.osm");
}

void testDirections() {
    writeSampleMap("test_map.osm");
    Graph graph;
    OSMParser parser;
    parser.loadMap("test_map.osm", graph);

    int n1 = graph.indexOfOsmId(1);
    int n2 = graph.indexOfOsmId(2);
    int n3 = graph.indexOfOsmId(3);
    int n4 = graph.indexOfOsmId(4);

    check(findEdge(graph, n1, n2) != nullptr && findEdge(graph, n2, n1) != nullptr, "residential street goes both ways");
    check(findEdge(graph, n2, n3) != nullptr && findEdge(graph, n3, n2) != nullptr, "second part of the street goes both ways");
    check(findEdge(graph, n3, n4) != nullptr, "oneway=yes goes from 3 to 4");
    check(findEdge(graph, n4, n3) == nullptr, "oneway=yes has no way back");
    check(findEdge(graph, n1, n4) != nullptr, "oneway=-1 is turned around");
    check(findEdge(graph, n4, n1) == nullptr, "oneway=-1 has no edge in the written direction");
    check(findEdge(graph, n2, n4) != nullptr, "motorway is one way by default");
    check(findEdge(graph, n4, n2) == nullptr, "motorway has no way back");
    check(findEdge(graph, n1, n3) == nullptr, "no road between 1 and 3");
    remove("test_map.osm");
}

void testWeightsAndNames() {
    writeSampleMap("test_map.osm");
    Graph graph;
    OSMParser parser;
    parser.loadMap("test_map.osm", graph);

    int n1 = graph.indexOfOsmId(1);
    int n2 = graph.indexOfOsmId(2);
    int n3 = graph.indexOfOsmId(3);
    int n4 = graph.indexOfOsmId(4);

    double km12 = Utils::haversineKm(33.68, 73.04, 33.68, 73.05);
    const Edge* street = findEdge(graph, n1, n2);
    check(nearlyEqual(street->distanceKm, km12), "distance comes from haversine");
    check(nearlyEqual(street->timeMin, km12 / 25 * 60), "residential speed is 25 km/h");
    check(street->roadName == "Street A", "road name is kept");
    check(!street->blocked, "roads start open");

    double km34 = Utils::haversineKm(33.69, 73.05, 33.69, 73.04);
    const Edge* mainRoad = findEdge(graph, n3, n4);
    check(nearlyEqual(mainRoad->timeMin, km34 / 50 * 60), "primary speed is 50 km/h");
    check(mainRoad->roadName == "Main Boulevard", "primary road name");

    const Edge* back = findEdge(graph, n1, n4);
    double km41 = Utils::haversineKm(33.69, 73.04, 33.68, 73.04);
    check(nearlyEqual(back->distanceKm, km41), "reversed road has the same length");
    check(nearlyEqual(back->timeMin, km41 / 40 * 60), "secondary speed is 40 km/h");

    const Edge* motorway = findEdge(graph, n2, n4);
    check(motorway->roadName == "motorway", "road without a name uses its type");
    check(nearlyEqual(motorway->timeMin, motorway->distanceKm / 100 * 60), "motorway speed is 100 km/h");
    remove("test_map.osm");
}

void testSpecialCases() {
    ofstream out("test_special.osm");
    out << "<osm version=\"0.6\">" << endl;
    writeNode(out, 1, 33.0, 73.0);
    writeNode(out, 2, 33.0, 73.001);
    writeNode(out, 3, 33.001, 73.001);
    writeNode(out, 4, 33.001, 73.0);

    writeWayStart(out, 1);
    writeRef(out, 1);
    writeRef(out, 2);
    writeRef(out, 3);
    writeRef(out, 4);
    writeRef(out, 1);
    writeTag(out, "highway", "residential");
    writeTag(out, "junction", "roundabout");
    writeWayEnd(out);

    writeWayStart(out, 2);
    writeRef(out, 1);
    writeRef(out, 3);
    writeTag(out, "highway", "motorway");
    writeTag(out, "oneway", "no");
    writeWayEnd(out);

    writeWayStart(out, 3);
    writeRef(out, 2);
    writeRef(out, 2);
    writeTag(out, "highway", "residential");
    writeWayEnd(out);

    out << " <way id=\"4\"/>" << endl;

    writeWayStart(out, 5);
    writeRef(out, 4);
    writeRef(out, 3);
    writeTag(out, "highway", "cycleway");
    writeWayEnd(out);

    out << "</osm>" << endl;
    out.close();

    Graph graph;
    OSMParser parser;
    int segments = parser.loadMap("test_special.osm", graph);
    int n1 = graph.indexOfOsmId(1);
    int n2 = graph.indexOfOsmId(2);
    int n3 = graph.indexOfOsmId(3);

    check(segments == 5, "four roundabout segments and one motorway segment");
    check(findEdge(graph, n1, n2) != nullptr && findEdge(graph, n2, n1) == nullptr, "roundabout is one way");
    check(findEdge(graph, n1, n3) != nullptr && findEdge(graph, n3, n1) != nullptr, "oneway=no beats the motorway default");
    check(findEdge(graph, n2, n2) == nullptr, "a segment from a node to itself is not added");
    check(graph.indexOfOsmId(4) != -1, "node 4 is on the roundabout");
    remove("test_special.osm");
}

void testMissingFile() {
    Graph graph;
    OSMParser parser;
    check(parser.loadMap("this_file_is_not_here.osm", graph) == -1, "missing file gives -1");
    check(graph.getNodeCount() == 0, "nothing loaded");
}

void testLoadNodesStillLoadsEverything() {
    writeSampleMap("test_map.osm");
    Graph graph;
    OSMParser parser;
    check(parser.loadNodes("test_map.osm", graph) == 7, "loadNodes still loads all seven nodes");
    check(graph.getEdgeCount() == 0, "loadNodes adds no roads");
    remove("test_map.osm");
}

int main() {
    testNodesAndCounts();
    testDirections();
    testWeightsAndNames();
    testSpecialCases();
    testMissingFile();
    testLoadNodesStillLoadsEverything();

    if (failures == 0) {
        cout << "test_osm_roads: all passed" << endl;
        return 0;
    }
    cout << "test_osm_roads: " << failures << " failed" << endl;
    return 1;
}
