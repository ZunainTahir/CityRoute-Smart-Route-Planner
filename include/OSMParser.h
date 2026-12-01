#pragma once
#include <string>
#include <fstream>
#include <unordered_map>
#include "Graph.h"
using namespace std;

const int MAX_WAY_NODES = 2000;

struct WayInfo {
    long long refs[MAX_WAY_NODES];
    int refCount;
    string highway;
    string name;
    string oneway;
    string junction;
    string access;
    string motorVehicle;

    WayInfo() {
        clear();
    }

    void clear() {
        refCount = 0;
        highway = "";
        name = "";
        oneway = "";
        junction = "";
        access = "";
        motorVehicle = "";
    }
};

class OSMParser {
private:
    unordered_map<long long, int> roadNodes;

    string getAttribute(const string& line, const string& name) const;
    string decodeEntities(const string& text) const;
    double speedForType(const string& highway) const;
    bool canDrive(const WayInfo& way) const;
    bool isOneWay(const WayInfo& way) const;
    bool isReversed(const WayInfo& way) const;
    bool readNextWay(ifstream& file, WayInfo& way) const;
    int loadNodesFiltered(const string& filename, Graph& graph, bool onlyRoadNodes);
    bool markRoadNodes(const string& filename);
    int addRoads(const string& filename, Graph& graph);

public:
    int loadNodes(const string& filename, Graph& graph);
    int loadMap(const string& filename, Graph& graph);
};
