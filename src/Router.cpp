#include "Router.h"
#include "MinHeap.h"
#include "ArrayStack.h"

const double NO_PATH = 1e18;

Router::Router(const Graph& g) {
    graph = &g;
}

bool Router::dijkstra(int source, int destination, PathResult& result, Metric metric) const {
    result.clear();
    int n = graph->getNodeCount();
    if (source < 0 || source >= n || destination < 0 || destination >= n) {
        return false;
    }

    double* cost = new double[n];
    double* km = new double[n];
    double* minutes = new double[n];
    int* parent = new int[n];
    bool* settled = new bool[n];
    for (int i = 0; i < n; i++) {
        cost[i] = NO_PATH;
        km[i] = 0;
        minutes[i] = 0;
        parent[i] = -1;
        settled[i] = false;
    }
    cost[source] = 0;

    MinHeap heap;
    heap.push(0, source);
    HeapItem item;
    int visited = 0;
    bool found = false;

    while (heap.pop(item)) {
        int current = item.node;
        if (settled[current]) {
            continue;
        }
        settled[current] = true;
        visited++;
        if (current == destination) {
            found = true;
            break;
        }

        EdgeNode* p = graph->getNeighbors(current)->getHead();
        while (p != nullptr) {
            const Edge& road = p->data;
            if (!road.blocked && !settled[road.to]) {
                double weight = road.distanceKm;
                if (metric == BY_TIME) {
                    weight = road.timeMin;
                }
                double newCost = cost[current] + weight;
                if (newCost < cost[road.to]) {
                    cost[road.to] = newCost;
                    km[road.to] = km[current] + road.distanceKm;
                    minutes[road.to] = minutes[current] + road.timeMin;
                    parent[road.to] = current;
                    heap.push(newCost, road.to);
                }
            }
            p = p->next;
        }
    }

    result.nodesVisited = visited;
    if (found) {
        ArrayStack<int> pathStack;
        int step = destination;
        while (step != -1) {
            pathStack.push(step);
            step = parent[step];
        }

        result.nodeCount = pathStack.size();
        result.nodes = new int[result.nodeCount];
        int value = 0;
        int index = 0;
        while (pathStack.pop(value)) {
            result.nodes[index] = value;
            index++;
        }
        result.totalDistanceKm = km[destination];
        result.totalTimeMin = minutes[destination];
    }

    delete[] cost;
    delete[] km;
    delete[] minutes;
    delete[] parent;
    delete[] settled;
    return found;
}

double Router::shortestDistanceKm(int source, int destination) const {
    PathResult result;
    if (!dijkstra(source, destination, result, BY_DISTANCE)) {
        return -1;
    }
    return result.totalDistanceKm;
}
