#include "Router.h"
#include "MinHeap.h"
#include "ArrayStack.h"
#include "LinkedQueue.h"
#include "LinkedStack.h"
#include "Utils.h"

const double NO_PATH = 1e18;
const double FASTEST_SPEED_KMH = 100;

Router::Router(const Graph& g) {
    graph = &g;
}

void Router::buildPath(int* parent, int destination, PathResult& result) const {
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
}

double Router::estimate(int node, int destination, Metric metric) const {
    const Node* a = graph->getNode(node);
    const Node* b = graph->getNode(destination);
    double km = Utils::haversineKm(a->lat, a->lon, b->lat, b->lon);
    if (metric == BY_TIME) {
        return km / FASTEST_SPEED_KMH * 60;
    }
    return km;
}

bool Router::findPath(int source, int destination, PathResult& result, Metric metric, bool useEstimate) const {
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
    double startPriority = 0;
    if (useEstimate) {
        startPriority = estimate(source, destination, metric);
    }
    heap.push(startPriority, source);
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
                    double priority = newCost;
                    if (useEstimate) {
                        priority = newCost + estimate(road.to, destination, metric);
                    }
                    heap.push(priority, road.to);
                }
            }
            p = p->next;
        }
    }

    result.nodesVisited = visited;
    if (found) {
        buildPath(parent, destination, result);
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

bool Router::dijkstra(int source, int destination, PathResult& result, Metric metric) const {
    return findPath(source, destination, result, metric, false);
}

bool Router::aStar(int source, int destination, PathResult& result, Metric metric) const {
    return findPath(source, destination, result, metric, true);
}

bool Router::bfs(int source, int destination, PathResult& result) const {
    result.clear();
    int n = graph->getNodeCount();
    if (source < 0 || source >= n || destination < 0 || destination >= n) {
        return false;
    }

    double* km = new double[n];
    double* minutes = new double[n];
    int* parent = new int[n];
    bool* seen = new bool[n];
    for (int i = 0; i < n; i++) {
        km[i] = 0;
        minutes[i] = 0;
        parent[i] = -1;
        seen[i] = false;
    }

    LinkedQueue<int> queue;
    queue.enqueue(source);
    seen[source] = true;
    int visited = 0;
    bool found = false;
    int current = 0;

    while (queue.dequeue(current)) {
        visited++;
        if (current == destination) {
            found = true;
            break;
        }

        EdgeNode* p = graph->getNeighbors(current)->getHead();
        while (p != nullptr) {
            const Edge& road = p->data;
            if (!road.blocked && !seen[road.to]) {
                seen[road.to] = true;
                parent[road.to] = current;
                km[road.to] = km[current] + road.distanceKm;
                minutes[road.to] = minutes[current] + road.timeMin;
                queue.enqueue(road.to);
            }
            p = p->next;
        }
    }

    result.nodesVisited = visited;
    if (found) {
        buildPath(parent, destination, result);
        result.totalDistanceKm = km[destination];
        result.totalTimeMin = minutes[destination];
    }

    delete[] km;
    delete[] minutes;
    delete[] parent;
    delete[] seen;
    return found;
}

bool Router::isConnected(int a, int b) const {
    int n = graph->getNodeCount();
    if (a < 0 || a >= n || b < 0 || b >= n) {
        return false;
    }
    if (a == b) {
        return true;
    }

    bool* seen = new bool[n];
    for (int i = 0; i < n; i++) {
        seen[i] = false;
    }

    LinkedStack<int> stack;
    stack.push(a);
    seen[a] = true;
    bool found = false;
    int current = 0;

    while (stack.pop(current)) {
        if (current == b) {
            found = true;
            break;
        }
        EdgeNode* p = graph->getNeighbors(current)->getHead();
        while (p != nullptr) {
            if (!p->data.blocked && !seen[p->data.to]) {
                seen[p->data.to] = true;
                stack.push(p->data.to);
            }
            p = p->next;
        }
    }

    delete[] seen;
    return found;
}

double Router::shortestDistanceKm(int source, int destination) const {
    PathResult result;
    if (!dijkstra(source, destination, result, BY_DISTANCE)) {
        return -1;
    }
    return result.totalDistanceKm;
}
