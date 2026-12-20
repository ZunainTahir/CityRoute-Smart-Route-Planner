#pragma once
#include <string>
#include "DoublyLinkedList.h"
#include "LinkedStack.h"
#include "Router.h"
using namespace std;

const int MAX_STOPS = 8;
const double NO_ROUTE = 1e18;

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

struct Action {
    int type;
    int index;
    int toIndex;
    Stop stop;
    Stop before[MAX_STOPS];
    int beforeCount;

    Action() {
        type = 0;
        index = 0;
        toIndex = 0;
        beforeCount = 0;
    }
};

class TripPlanner {
private:
    DoublyLinkedList<Stop> stops;
    LinkedStack<Action> undoStack;

    double matrix[MAX_STOPS][MAX_STOPS];
    int current[MAX_STOPS];
    int best[MAX_STOPS];
    bool used[MAX_STOPS];
    double bestLength;
    int searchCount;
    bool searchReturns;

    void permute(int position, double lengthSoFar) {
        if (position == searchCount) {
            double total = lengthSoFar;
            if (searchReturns) {
                double back = matrix[current[searchCount - 1]][0];
                if (back >= NO_ROUTE) {
                    return;
                }
                total = total + back;
            }
            if (total < bestLength) {
                bestLength = total;
                for (int i = 0; i < searchCount; i++) {
                    best[i] = current[i];
                }
            }
            return;
        }

        for (int candidate = 1; candidate < searchCount; candidate++) {
            if (used[candidate]) {
                continue;
            }
            double step = matrix[current[position - 1]][candidate];
            if (step >= NO_ROUTE) {
                continue;
            }
            double newLength = lengthSoFar + step;
            if (newLength >= bestLength) {
                continue;
            }
            used[candidate] = true;
            current[position] = candidate;
            permute(position + 1, newLength);
            used[candidate] = false;
        }
    }

    void rememberOrder(Action& action) {
        int count = stops.size();
        action.beforeCount = count;
        for (int i = 0; i < count; i++) {
            action.before[i] = *stops.at(i);
        }
    }

public:
    bool addStop(const string& name, int node) {
        if (stops.size() >= MAX_STOPS) {
            return false;
        }
        Stop stop;
        stop.name = name;
        stop.node = node;
        stops.pushBack(stop);

        Action action;
        action.type = ACTION_ADD;
        action.index = stops.size() - 1;
        undoStack.push(action);
        return true;
    }

    bool removeStop(int index) {
        Stop* stop = stops.at(index);
        if (stop == nullptr) {
            return false;
        }
        Action action;
        action.type = ACTION_REMOVE;
        action.index = index;
        action.stop = *stop;
        stops.removeAt(index);
        undoStack.push(action);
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

        Action action;
        action.type = ACTION_MOVE;
        action.index = from;
        action.toIndex = to;
        undoStack.push(action);
        return true;
    }

    bool undo() {
        Action action;
        if (!undoStack.pop(action)) {
            return false;
        }

        if (action.type == ACTION_ADD) {
            stops.removeAt(action.index);
        } else if (action.type == ACTION_REMOVE) {
            stops.insertAt(action.index, action.stop);
        } else if (action.type == ACTION_MOVE) {
            stops.moveItem(action.toIndex, action.index);
        } else if (action.type == ACTION_REORDER) {
            stops.clear();
            for (int i = 0; i < action.beforeCount; i++) {
                stops.pushBack(action.before[i]);
            }
        }
        return true;
    }

    void clearStops() {
        stops.clear();
        undoStack.clear();
    }

    int getStopCount() const {
        return stops.size();
    }

    int getUndoCount() const {
        return undoStack.size();
    }

    const Stop* getStop(int index) const {
        return stops.at(index);
    }

    bool bestOrderFor(const double distances[MAX_STOPS][MAX_STOPS], int count, bool returnToStart,
                      int resultOrder[], double& length) {
        if (count < 1 || count > MAX_STOPS) {
            return false;
        }
        if (count == 1) {
            resultOrder[0] = 0;
            length = 0;
            return true;
        }

        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                matrix[i][j] = distances[i][j];
            }
            used[i] = false;
            best[i] = i;
        }
        searchCount = count;
        searchReturns = returnToStart;
        current[0] = 0;
        used[0] = true;
        bestLength = NO_ROUTE;

        permute(1, 0);
        if (bestLength >= NO_ROUTE) {
            return false;
        }
        for (int i = 0; i < count; i++) {
            resultOrder[i] = best[i];
        }
        length = bestLength;
        return true;
    }

    double routeLength(const Router& router, bool returnToStart) const {
        int count = stops.size();
        if (count < 2) {
            return 0;
        }
        double total = 0;
        for (int i = 0; i + 1 < count; i++) {
            double d = router.shortestDistanceKm(stops.at(i)->node, stops.at(i + 1)->node);
            if (d < 0) {
                return -1;
            }
            total = total + d;
        }
        if (returnToStart) {
            double d = router.shortestDistanceKm(stops.at(count - 1)->node, stops.at(0)->node);
            if (d < 0) {
                return -1;
            }
            total = total + d;
        }
        return total;
    }

    bool optimize(const Router& router, bool returnToStart, double& totalKm) {
        int count = stops.size();
        if (count < 2) {
            return false;
        }

        double distances[MAX_STOPS][MAX_STOPS];
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                if (i == j) {
                    distances[i][j] = 0;
                } else {
                    double d = router.shortestDistanceKm(stops.at(i)->node, stops.at(j)->node);
                    if (d < 0) {
                        distances[i][j] = NO_ROUTE;
                    } else {
                        distances[i][j] = d;
                    }
                }
            }
        }

        int order[MAX_STOPS];
        double length = 0;
        if (!bestOrderFor(distances, count, returnToStart, order, length)) {
            return false;
        }

        Action action;
        action.type = ACTION_REORDER;
        rememberOrder(action);
        undoStack.push(action);

        DoublyLinkedList<Stop> reordered;
        for (int i = 0; i < count; i++) {
            reordered.pushBack(*stops.at(order[i]));
        }
        stops = reordered;
        totalKm = length;
        return true;
    }
};
