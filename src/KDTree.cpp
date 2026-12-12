#include "KDTree.h"
#include "MergeSort.h"
#include "Utils.h"
#include <cmath>
using namespace std;

KDTree::KDTree() {
    root = nullptr;
    graph = nullptr;
    lonScale = 1;
}

KDTree::~KDTree() {
    deleteTree(root);
}

void KDTree::deleteTree(KDNode* current) {
    if (current == nullptr) {
        return;
    }
    deleteTree(current->left);
    deleteTree(current->right);
    delete current;
}

KDTree::KDNode* KDTree::buildTree(int* ids, int start, int end, int depth) {
    if (start >= end) {
        return nullptr;
    }

    int count = end - start;
    SortItem* items = new SortItem[count];
    for (int i = 0; i < count; i++) {
        const Node* n = graph->getNode(ids[start + i]);
        items[i].id = ids[start + i];
        if (depth % 2 == 0) {
            items[i].key = n->lat;
        } else {
            items[i].key = n->lon;
        }
    }
    mergeSortItems(items, count);
    for (int i = 0; i < count; i++) {
        ids[start + i] = items[i].id;
    }
    delete[] items;

    int middle = start + count / 2;
    KDNode* node = new KDNode(ids[middle]);
    node->left = buildTree(ids, start, middle, depth + 1);
    node->right = buildTree(ids, middle + 1, end, depth + 1);
    return node;
}

void KDTree::build(const Graph& g) {
    int count = g.getNodeCount();
    int* all = new int[count];
    for (int i = 0; i < count; i++) {
        all[i] = i;
    }
    buildFrom(g, all, count);
    delete[] all;
}

void KDTree::buildFrom(const Graph& g, const int* nodes, int count) {
    deleteTree(root);
    root = nullptr;
    graph = &g;
    lonScale = 1;
    if (count <= 0) {
        return;
    }

    int* ids = new int[count];
    for (int i = 0; i < count; i++) {
        ids[i] = nodes[i];
    }

    const Node* first = g.getNode(ids[0]);
    double pi = 3.14159265358979323846;
    lonScale = cos(first->lat * pi / 180.0);

    root = buildTree(ids, 0, count, 0);
    delete[] ids;
}

double KDTree::planarDistance(const Node* node, double lat, double lon) const {
    double dLat = lat - node->lat;
    double dLon = (lon - node->lon) * lonScale;
    return dLat * dLat + dLon * dLon;
}

void KDTree::search(KDNode* current, double lat, double lon, int depth, int& best, double& bestDistance) const {
    if (current == nullptr) {
        return;
    }

    const Node* n = graph->getNode(current->node);
    double d = planarDistance(n, lat, lon);
    if (d < bestDistance) {
        bestDistance = d;
        best = current->node;
    }

    double diff = 0;
    if (depth % 2 == 0) {
        diff = lat - n->lat;
    } else {
        diff = (lon - n->lon) * lonScale;
    }

    KDNode* nearSide = current->left;
    KDNode* farSide = current->right;
    if (diff > 0) {
        nearSide = current->right;
        farSide = current->left;
    }

    search(nearSide, lat, lon, depth + 1, best, bestDistance);
    if (diff * diff < bestDistance) {
        search(farSide, lat, lon, depth + 1, best, bestDistance);
    }
}

int KDTree::nearest(double lat, double lon, double* outDistanceKm) const {
    if (root == nullptr) {
        return -1;
    }

    int best = -1;
    double bestDistance = 1e18;
    search(root, lat, lon, 0, best, bestDistance);

    if (outDistanceKm != nullptr) {
        const Node* n = graph->getNode(best);
        *outDistanceKm = Utils::haversineKm(lat, lon, n->lat, n->lon);
    }
    return best;
}

bool KDTree::isEmpty() const {
    return root == nullptr;
}
