#pragma once
#include "Graph.h"

class KDTree {
private:
    struct KDNode {
        int node;
        KDNode* left;
        KDNode* right;

        KDNode(int index) {
            node = index;
            left = nullptr;
            right = nullptr;
        }
    };

    KDNode* root;
    const Graph* graph;
    double lonScale;

    KDNode* buildTree(int* ids, int start, int end, int depth);
    void search(KDNode* current, double lat, double lon, int depth, int& best, double& bestDistance) const;
    void deleteTree(KDNode* current);
    double planarDistance(const Node* node, double lat, double lon) const;

public:
    KDTree();
    ~KDTree();

    KDTree(const KDTree&) = delete;
    KDTree& operator=(const KDTree&) = delete;

    void build(const Graph& g);
    void buildFrom(const Graph& g, const int* nodes, int count);
    int nearest(double lat, double lon, double* outDistanceKm = nullptr) const;
    bool isEmpty() const;
};
