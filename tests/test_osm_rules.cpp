#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include "Graph.h"
#include "OSMParser.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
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

void writeNode(ofstream& out, int id) {
    out << " <node id=\"" << id << "\" lat=\"" << (33.0 + id * 0.001) << "\" lon=\"73.05\"/>" << endl;
}

void writeRoad(ofstream& out, int wayId, int from, int to, string highway, string extraTags) {
    out << " <way id=\"" << wayId << "\">" << endl;
    out << "  <nd ref=\"" << from << "\"/>" << endl;
    out << "  <nd ref=\"" << to << "\"/>" << endl;
    out << "  <tag k=\"highway\" v=\"" << highway << "\"/>" << endl;
    out << extraTags;
    out << " </way>" << endl;
}

string tag(string key, string value) {
    return "  <tag k=\"" + key + "\" v=\"" + value + "\"/>\n";
}

void writeRulesMap(string fileName) {
    ofstream out(fileName.c_str());
    out << "<osm version=\"0.6\">" << endl;
    for (int i = 1; i <= 10; i++) {
        writeNode(out, i);
    }
    writeRoad(out, 1, 1, 2, "residential", tag("name", "Ali &amp; Sons Road"));
    writeRoad(out, 2, 2, 3, "residential", tag("name", "&quot;Mall&quot; Road"));
    writeRoad(out, 3, 3, 4, "residential", tag("name", "Tom &amp;amp; Jerry"));
    writeRoad(out, 4, 4, 5, "residential", tag("name", "Plain Road"));
    writeRoad(out, 5, 5, 6, "residential", tag("access", "private"));
    writeRoad(out, 6, 6, 7, "residential", tag("access", "no") + tag("motor_vehicle", "yes"));
    writeRoad(out, 7, 7, 8, "primary", tag("motor_vehicle", "no"));
    writeRoad(out, 8, 8, 9, "residential", tag("access", "customers"));
    writeRoad(out, 9, 9, 10, "service", tag("access", "destination"));
    out << "</osm>" << endl;
    out.close();
}

void testNames() {
    writeRulesMap("test_rules.osm");
    Graph graph;
    OSMParser parser;
    parser.loadMap("test_rules.osm", graph);

    int n1 = graph.indexOfOsmId(1);
    int n2 = graph.indexOfOsmId(2);
    int n3 = graph.indexOfOsmId(3);
    int n4 = graph.indexOfOsmId(4);
    int n5 = graph.indexOfOsmId(5);

    check(findEdge(graph, n1, n2)->roadName == "Ali & Sons Road", "&amp; becomes &");
    check(findEdge(graph, n2, n3)->roadName == "\"Mall\" Road", "&quot; becomes a quote");
    check(findEdge(graph, n3, n4)->roadName == "Tom &amp; Jerry", "an escaped ampersand is decoded only once");
    check(findEdge(graph, n4, n5)->roadName == "Plain Road", "a plain name stays the same");
    remove("test_rules.osm");
}

void testAccessRules() {
    writeRulesMap("test_rules.osm");
    Graph graph;
    OSMParser parser;
    int segments = parser.loadMap("test_rules.osm", graph);

    check(segments == 7, "seven roads can be driven");
    check(graph.getNodeCount() == 10, "all ten nodes are on a drivable road");

    int n[11];
    for (int i = 1; i <= 10; i++) {
        n[i] = graph.indexOfOsmId(i);
    }
    check(findEdge(graph, n[5], n[6]) == nullptr, "access=private is skipped");
    check(findEdge(graph, n[6], n[7]) != nullptr, "motor_vehicle=yes beats access=no");
    check(findEdge(graph, n[7], n[8]) == nullptr, "motor_vehicle=no is skipped");
    check(findEdge(graph, n[8], n[9]) != nullptr, "access=customers is allowed");
    check(findEdge(graph, n[9], n[10]) != nullptr, "access=destination is allowed");
    remove("test_rules.osm");
}

int main() {
    testNames();
    testAccessRules();

    if (failures == 0) {
        cout << "test_osm_rules: all passed" << endl;
        return 0;
    }
    cout << "test_osm_rules: " << failures << " failed" << endl;
    return 1;
}
