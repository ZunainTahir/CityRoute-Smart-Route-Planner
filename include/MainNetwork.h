#pragma once
#include "Graph.h"

class MainNetwork {
private:
    bool* inside;
    int total;
    int insideCount;
    int hub;
    int first;
    int last;

    void markReachable(const Graph& graph, SinglyLinkedList<int>* reverse, int start, bool backwards, bool* marked) const;

public:
    MainNetwork(const Graph& graph);
    ~MainNetwork();

    MainNetwork(const MainNetwork&) = delete;
    MainNetwork& operator=(const MainNetwork&) = delete;

    bool contains(int node) const;
    int size() const;
    int getHub() const;
    int firstNode() const;
    int lastNode() const;
};
