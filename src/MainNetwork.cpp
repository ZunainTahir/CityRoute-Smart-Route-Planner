#include "MainNetwork.h"
#include "LinkedQueue.h"

void MainNetwork::markReachable(const Graph& graph, SinglyLinkedList<int>* reverse, int start, bool backwards, bool* marked) const {
    for (int i = 0; i < total; i++) {
        marked[i] = false;
    }

    LinkedQueue<int> queue;
    queue.enqueue(start);
    marked[start] = true;
    int current = 0;

    while (queue.dequeue(current)) {
        if (backwards) {
            SinglyLinkedList<int>::ListNode* q = reverse[current].getHead();
            while (q != nullptr) {
                if (!marked[q->data]) {
                    marked[q->data] = true;
                    queue.enqueue(q->data);
                }
                q = q->next;
            }
        } else {
            EdgeNode* p = graph.getNeighbors(current)->getHead();
            while (p != nullptr) {
                if (!marked[p->data.to]) {
                    marked[p->data.to] = true;
                    queue.enqueue(p->data.to);
                }
                p = p->next;
            }
        }
    }
}

MainNetwork::MainNetwork(const Graph& graph) {
    total = graph.getNodeCount();
    inside = new bool[total];
    for (int i = 0; i < total; i++) {
        inside[i] = false;
    }
    insideCount = 0;
    hub = -1;
    first = -1;
    last = -1;
    if (total == 0) {
        return;
    }

    SinglyLinkedList<int>* reverse = new SinglyLinkedList<int>[total];
    for (int i = 0; i < total; i++) {
        EdgeNode* p = graph.getNeighbors(i)->getHead();
        while (p != nullptr) {
            reverse[p->data.to].pushBack(i);
            p = p->next;
        }
    }

    int* area = new int[total];
    for (int i = 0; i < total; i++) {
        area[i] = -1;
    }
    int areaCount = 0;
    int bestArea = -1;
    int bestSize = 0;
    LinkedQueue<int> queue;

    for (int start = 0; start < total; start++) {
        if (area[start] != -1) {
            continue;
        }
        int size = 0;
        area[start] = areaCount;
        queue.enqueue(start);
        int current = 0;

        while (queue.dequeue(current)) {
            size++;
            EdgeNode* p = graph.getNeighbors(current)->getHead();
            while (p != nullptr) {
                if (area[p->data.to] == -1) {
                    area[p->data.to] = areaCount;
                    queue.enqueue(p->data.to);
                }
                p = p->next;
            }
            SinglyLinkedList<int>::ListNode* q = reverse[current].getHead();
            while (q != nullptr) {
                if (area[q->data] == -1) {
                    area[q->data] = areaCount;
                    queue.enqueue(q->data);
                }
                q = q->next;
            }
        }

        if (size > bestSize) {
            bestSize = size;
            bestArea = areaCount;
        }
        areaCount++;
    }

    int bestDegree = -1;
    for (int i = 0; i < total; i++) {
        if (area[i] == bestArea) {
            int degree = graph.getNeighbors(i)->size();
            if (degree > bestDegree) {
                bestDegree = degree;
                hub = i;
            }
        }
    }

    bool* canGo = new bool[total];
    bool* canReturn = new bool[total];
    markReachable(graph, reverse, hub, false, canGo);
    markReachable(graph, reverse, hub, true, canReturn);

    for (int i = 0; i < total; i++) {
        if (canGo[i] && canReturn[i]) {
            inside[i] = true;
            insideCount++;
            if (first == -1) {
                first = i;
            }
            last = i;
        }
    }

    delete[] reverse;
    delete[] area;
    delete[] canGo;
    delete[] canReturn;
}

MainNetwork::~MainNetwork() {
    delete[] inside;
}

bool MainNetwork::contains(int node) const {
    if (node < 0 || node >= total) {
        return false;
    }
    return inside[node];
}

int MainNetwork::size() const {
    return insideCount;
}

int MainNetwork::getHub() const {
    return hub;
}

int MainNetwork::firstNode() const {
    return first;
}

int MainNetwork::lastNode() const {
    return last;
}
