#pragma once
#include <string>
#include "Graph.h"
#include "MainNetwork.h"
#include "KDTree.h"
#include "PlaceBook.h"
#include "Router.h"
using namespace std;

struct RouteStep {
    string road;
    double km;

    RouteStep() {
        road = "";
        km = 0;
    }
};

class Navigator {
private:
    Graph graph;
    MainNetwork* network;
    KDTree tree;
    PlaceBook places;
    Router* router;
    bool loaded;

    string lowerText(const string& text) const;
    const Edge* findRoad(int from, int to) const;

public:
    Navigator();
    ~Navigator();

    Navigator(const Navigator&) = delete;
    Navigator& operator=(const Navigator&) = delete;

    bool loadMap(const string& fileName);
    bool isLoaded() const;

    const Graph& getGraph() const;
    const Router* getRouter() const;
    int getMainNetworkSize() const;
    int getPlaceCount() const;

    int nearestNode(double lat, double lon, double* distanceKm = nullptr) const;
    int searchPlaces(const string& prefix, double lat, double lon, PlaceMatch results[], int maxResults) const;
    bool findPlace(const string& name, int& node) const;

    bool route(int fromNode, int toNode, PathResult& result, Metric metric = BY_DISTANCE) const;
    int getRouteSteps(const PathResult& route, RouteStep steps[], int maxSteps) const;

    int setRoadsClosed(const string& roadName, bool closed);
};
