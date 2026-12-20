#pragma once
#include <string>
#include "DoublyLinkedList.h"
#include "LinkedStack.h"
#include "Router.h"
using namespace std;

const int MAX_STOPS = 8;

const int ACTION_ADD = 1;
const int ACTION_REMOVE = 2;
const int ACTION_MOVE = 3;
const int ACTION_REORDER = 4;

struct Stop {
    string name;
    int node;

    Stop() {
        name = "";
        node = -1;
    }
};

struct PlannerAction {
    int type;
    int first;
    int second;
    Stop stop;
    Stop oldOrder[MAX_STOPS];
    int oldCount;

    PlannerAction() {
        type = 0;
        first = 0;
        second = 0;
        oldCount = 0;
    }
};

class TripPlanner {
private:
    DoublyLinkedList<Stop> stops;
    LinkedStack<PlannerAction> history;

    static void search(double table[MAX_STOPS][MAX_STOPS], int count, bool returnToStart,
                       int depth, int current, double length, bool used[], int path[],
                       int best[], double& bestLength) {
        if (length >= bestLength || depth > MAX_STOPS || count > MAX_STOPS) {
            return;
        }
        if (depth == count) {
            double total = length;
            if (returnToStart) {
                total = total + table[current][0];
            }
            if (total < bestLength) {
                bestLength = total;
                for (int i = 0; i < count; i++) {
                    best[i] = path[i];
                }
            }
            return;
        }
        for (int next = 1; next < count && depth < MAX_STOPS; next++) {
            if (!used[next]) {
                used[next] = true;
                path[depth] = next;
                search(table, count, returnToStart, depth + 1, next, length + table[current][next],
                       used, path, best, bestLength);
                used[next] = false;
            }
        }
    }

    void saveOrder(PlannerAction& action) const {
        action.oldCount = stops.size();
        for (int i = 0; i < action.oldCount; i++) {
            action.oldOrder[i] = *stops.at(i);
        }
    }

public:
    int size() const {
        return stops.size();
    }

    bool getStop(int index, Stop& stop) const {
        Stop* found = stops.at(index);
        if (found == nullptr) {
            return false;
        }
        stop = *found;
        return true;
    }

    bool canUndo() const {
        return !history.isEmpty();
    }

    bool addStop(const string& name, int node) {
        if (stops.size() >= MAX_STOPS) {
            return false;
        }
        Stop stop;
        stop.name = name;
        stop.node = node;
        stops.pushBack(stop);
        PlannerAction action;
        action.type = ACTION_ADD;
        action.first = stops.size() - 1;
        history.push(action);
        return true;
    }

    bool removeStop(int index) {
        Stop* found = stops.at(index);
        if (found == nullptr) {
            return false;
        }
        PlannerAction action;
        action.type = ACTION_REMOVE;
        action.first = index;
        action.stop = *found;
        stops.removeAt(index);
        history.push(action);
        return true;
    }

    bool moveStop(int from, int to) {
        if (from < 0 || from >= stops.size() || to < 0 || to >= stops.size()) {
            return false;
        }
        if (from == to) {
            return true;
        }
        stops.moveItem(from, to);
        PlannerAction action;
        action.type = ACTION_MOVE;
        action.first = from;
        action.second = to;
        history.push(action);
        return true;
    }

    bool undo() {
        PlannerAction action;
        if (!history.pop(action)) {
            return false;
        }
        if (action.type == ACTION_ADD) {
            stops.removeAt(action.first);
        } else if (action.type == ACTION_REMOVE) {
            stops.insertAt(action.first, action.stop);
        } else if (action.type == ACTION_MOVE) {
            stops.moveItem(action.second, action.first);
        } else if (action.type == ACTION_REORDER) {
            stops.clear();
            for (int i = 0; i < action.oldCount; i++) {
                stops.pushBack(action.oldOrder[i]);
            }
        }
        return true;
    }

    void clear() {
        stops.clear();
        history.clear();
    }

    bool buildTable(const Router& router, double table[MAX_STOPS][MAX_STOPS]) const {
        int count = stops.size();
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                if (i == j) {
                    table[i][j] = 0;
                } else {
                    double km = router.shortestDistanceKm(stops.at(i)->node, stops.at(j)->node);
                    if (km < 0) {
                        return false;
                    }
                    table[i][j] = km;
                }
            }
        }
        return true;
    }

    double routeLength(const Router& router, bool returnToStart) const {
        int count = stops.size();
        if (count < 2) {
            return 0;
        }
        double total = 0;
        for (int i = 0; i + 1 < count; i++) {
            double km = router.shortestDistanceKm(stops.at(i)->node, stops.at(i + 1)->node);
            if (km < 0) {
                return -1;
            }
            total = total + km;
        }
        if (returnToStart) {
            double km = router.shortestDistanceKm(stops.at(count - 1)->node, stops.at(0)->node);
            if (km < 0) {
                return -1;
            }
            total = total + km;
        }
        return total;
    }

    static double bestOrderFor(double table[MAX_STOPS][MAX_STOPS], int count, bool returnToStart, int order[]) {
        if (count < 1 || count > MAX_STOPS) {
            return -1;
        }
        bool used[MAX_STOPS];
        int path[MAX_STOPS];
        for (int i = 0; i < MAX_STOPS; i++) {
            used[i] = false;
            path[i] = 0;
            order[i] = i;
        }
        used[0] = true;
        path[0] = 0;
        double bestLength = 1e18;
        search(table, count, returnToStart, 1, 0, 0, used, path, order, bestLength);
        return bestLength;
    }

    bool optimize(const Router& router, bool returnToStart, double& km) {
        int count = stops.size();
        if (count < 3) {
            return false;
        }
        double table[MAX_STOPS][MAX_STOPS];
        if (!buildTable(router, table)) {
            return false;
        }
        int order[MAX_STOPS];
        km = bestOrderFor(table, count, returnToStart, order);

        PlannerAction action;
        action.type = ACTION_REORDER;
        saveOrder(action);

        Stop copy[MAX_STOPS];
        for (int i = 0; i < count; i++) {
            copy[i] = *stops.at(order[i]);
        }
        stops.clear();
        for (int i = 0; i < count; i++) {
            stops.pushBack(copy[i]);
        }
        history.push(action);
        return true;
    }
};
