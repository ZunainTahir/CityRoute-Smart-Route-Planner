#include <iostream>
#include <string>
#include "TripPlanner.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

bool nearlyEqual(double a, double b) {
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    return diff < 0.000001;
}

int main() {
    Graph graph;
    for (int i = 0; i < 5; i++) {
        graph.addNode(i + 1, 33.0 + i * 0.01, 73.0);
    }
    graph.addEdge(0, 1, 1, 2, "A", false);
    graph.addEdge(1, 2, 1, 2, "A", false);
    graph.addEdge(2, 3, 1, 2, "A", false);
    graph.addEdge(3, 4, 1, 2, "A", false);
    Router router(graph);

    TripPlanner planner;
    check(planner.size() == 0, "empty");
    check(!planner.undo(), "undo on empty");
    check(planner.addStop("s0", 0), "add 0");
    check(planner.addStop("s3", 3), "add 3");
    check(planner.addStop("s1", 1), "add 1");
    check(planner.addStop("s4", 4), "add 4");
    check(planner.size() == 4, "size 4");

    Stop stop;
    check(planner.getStop(1, stop) && stop.name == "s3", "stop 1");
    check(!planner.getStop(9, stop), "stop out of range");

    check(planner.moveStop(3, 1), "move");
    check(planner.getStop(1, stop) && stop.name == "s4", "moved stop");
    check(planner.undo(), "undo move");
    check(planner.getStop(1, stop) && stop.name == "s3", "undo restored");

    check(planner.removeStop(2), "remove");
    check(planner.size() == 3, "size after remove");
    check(planner.undo(), "undo remove");
    check(planner.size() == 4 && planner.getStop(2, stop) && stop.name == "s1", "remove restored");

    check(nearlyEqual(planner.routeLength(router, false), 8), "unsorted length");

    double km = 0;
    check(planner.optimize(router, false, km), "optimize");
    check(nearlyEqual(km, 4), "best length");
    check(planner.getStop(0, stop) && stop.name == "s0", "start stays");
    check(planner.getStop(1, stop) && stop.name == "s1", "second stop");
    check(planner.getStop(3, stop) && stop.name == "s4", "last stop");
    check(nearlyEqual(planner.routeLength(router, false), 4), "route length");
    check(planner.undo(), "undo optimize");
    check(planner.getStop(1, stop) && stop.name == "s3", "optimize undone");

    check(planner.addStop("a", 0) && planner.addStop("b", 1) && planner.addStop("c", 2) && planner.addStop("d", 3), "fill");
    check(planner.size() == 8, "full");
    check(!planner.addStop("e", 4), "over limit");
    planner.clear();
    check(planner.size() == 0 && !planner.canUndo(), "clear");

    double table[MAX_STOPS][MAX_STOPS];
    for (int i = 0; i < MAX_STOPS; i++) {
        for (int j = 0; j < MAX_STOPS; j++) {
            table[i][j] = (i == j) ? 0 : 10;
        }
    }
    table[0][2] = 1;
    table[2][1] = 1;
    table[1][3] = 1;
    int order[MAX_STOPS];
    double best = TripPlanner::bestOrderFor(table, 4, false, order);
    check(nearlyEqual(best, 3), "table best");
    check(order[0] == 0 && order[1] == 2 && order[2] == 1 && order[3] == 3, "table order");

    if (failures == 0) {
        cout << "test_trip_planner: all passed" << endl;
        return 0;
    }
    return 1;
}
