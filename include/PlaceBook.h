#pragma once
#include <string>
#include "Graph.h"
#include "MainNetwork.h"
#include "Trie.h"
using namespace std;

struct PlaceMatch {
    string name;
    int node;
    double distanceKm;

    PlaceMatch() {
        name = "";
        node = -1;
        distanceKm = 0;
    }
};

class PlaceBook {
private:
    Trie trie;
    string* names;
    int* nodes;
    int count;
    int capacity;
    const Graph* graph;

    void grow();
    bool isGenericName(const string& name) const;
    void addPlace(const string& name, int node);

public:
    PlaceBook();
    ~PlaceBook();

    PlaceBook(const PlaceBook&) = delete;
    PlaceBook& operator=(const PlaceBook&) = delete;

    void build(const Graph& g, const MainNetwork& network);
    int getPlaceCount() const;
    string getPlaceName(int index) const;
    int getPlaceNode(int index) const;
    bool findPlace(const string& name, int& node) const;
    int search(const string& prefix, double lat, double lon, PlaceMatch results[], int maxResults) const;
};
