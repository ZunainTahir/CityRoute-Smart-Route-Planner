#pragma once
#include "Graph.h"

enum Metric { BY_DISTANCE, BY_TIME };

struct PathResult {
    double totalDistanceKm;
    double totalTimeMin;
    int nodesVisited;
    int* nodes;
    int nodeCount;

    PathResult() {
        nodes = nullptr;
        clear();
    }

    ~PathResult() {
        delete[] nodes;
    }

    void clear() {
        delete[] nodes;
        nodes = nullptr;
        nodeCount = 0;
        totalDistanceKm = 0;
        totalTimeMin = 0;
        nodesVisited = 0;
    }

    PathResult(const PathResult&) = delete;
    PathResult& operator=(const PathResult&) = delete;
};

class Router {
private:
    const Graph* graph;
    void buildPath(int* parent, int destination, PathResult& result) const;
    double estimate(int node, int destination, Metric metric) const;
    bool findPath(int source, int destination, PathResult& result, Metric metric, bool useEstimate) const;

public:
    Router(const Graph& g);

    bool dijkstra(int source, int destination, PathResult& result, Metric metric = BY_DISTANCE) const;
    bool aStar(int source, int destination, PathResult& result, Metric metric = BY_DISTANCE) const;
    bool bfs(int source, int destination, PathResult& result) const;

    bool isConnected(int a, int b) const;

    double shortestDistanceKm(int source, int destination) const;
};
