#include "PlaceBook.h"
#include "MergeSort.h"
#include "Utils.h"

const int MAX_CANDIDATES = 500;

PlaceBook::PlaceBook() {
    capacity = 100;
    count = 0;
    names = new string[capacity];
    nodes = new int[capacity];
    graph = nullptr;
}

PlaceBook::~PlaceBook() {
    delete[] names;
    delete[] nodes;
}

void PlaceBook::grow() {
    int newCapacity = capacity * 2;
    string* biggerNames = new string[newCapacity];
    int* biggerNodes = new int[newCapacity];
    for (int i = 0; i < count; i++) {
        biggerNames[i] = names[i];
        biggerNodes[i] = nodes[i];
    }
    delete[] names;
    delete[] nodes;
    names = biggerNames;
    nodes = biggerNodes;
    capacity = newCapacity;
}

bool PlaceBook::isGenericName(const string& name) const {
    string generic[] = {"motorway", "motorway_link", "trunk", "trunk_link",
                        "primary", "primary_link", "secondary", "secondary_link",
                        "tertiary", "tertiary_link", "unclassified", "residential",
                        "living_street", "service", "road"};
    for (int i = 0; i < 15; i++) {
        if (name == generic[i]) {
            return true;
        }
    }
    return false;
}

void PlaceBook::addPlace(const string& name, int node) {
    if (count == capacity) {
        grow();
    }
    if (!trie.insert(name, count)) {
        return;
    }
    names[count] = name;
    nodes[count] = node;
    count++;
}

void PlaceBook::build(const Graph& g, const MainNetwork& network) {
    graph = &g;
    trie.clear();
    count = 0;

    int total = g.getNodeCount();
    for (int i = 0; i < total; i++) {
        if (!network.contains(i)) {
            continue;
        }
        EdgeNode* p = g.getNeighbors(i)->getHead();
        while (p != nullptr) {
            const Edge& road = p->data;
            if (network.contains(road.to) && !isGenericName(road.roadName)) {
                int existing = 0;
                if (!trie.find(road.roadName, existing)) {
                    addPlace(road.roadName, i);
                }
            }
            p = p->next;
        }
    }
}

int PlaceBook::getPlaceCount() const {
    return count;
}

string PlaceBook::getPlaceName(int index) const {
    if (index < 0 || index >= count) {
        return "";
    }
    return names[index];
}

int PlaceBook::getPlaceNode(int index) const {
    if (index < 0 || index >= count) {
        return -1;
    }
    return nodes[index];
}

bool PlaceBook::findPlace(const string& name, int& node) const {
    int index = 0;
    if (!trie.find(name, index)) {
        return false;
    }
    node = nodes[index];
    return true;
}

int PlaceBook::search(const string& prefix, double lat, double lon, PlaceMatch results[], int maxResults) const {
    if (graph == nullptr || maxResults <= 0) {
        return 0;
    }

    string words[MAX_CANDIDATES];
    int values[MAX_CANDIDATES];
    int found = trie.autocomplete(prefix, words, values, MAX_CANDIDATES);
    if (found == 0) {
        return 0;
    }

    SortItem* items = new SortItem[found];
    for (int i = 0; i < found; i++) {
        const Node* n = graph->getNode(nodes[values[i]]);
        items[i].key = Utils::haversineKm(lat, lon, n->lat, n->lon);
        items[i].id = values[i];
    }
    mergeSortItems(items, found);

    int take = found;
    if (take > maxResults) {
        take = maxResults;
    }
    for (int i = 0; i < take; i++) {
        results[i].name = names[items[i].id];
        results[i].node = nodes[items[i].id];
        results[i].distanceKm = items[i].key;
    }

    delete[] items;
    return take;
}
