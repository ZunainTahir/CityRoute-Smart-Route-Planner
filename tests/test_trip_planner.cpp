#include <iostream>
#include <string>
#include "Graph.h"
#include "Router.h"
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

int nextRandom(long long& seed, int limit) {
    seed = (seed * 1103515245LL + 12345) % 2147483648LL;
    return (int)((seed / 16) % limit);
}

string namesInOrder(const TripPlanner& planner) {
    string result = "";
    for (int i = 0; i < planner.getStopCount(); i++) {
        if (i > 0) {
            result = result + ",";
        }
        result = result + planner.getStop(i)->name;
    }
    return result;
}

void fillStops(TripPlanner& planner) {
    planner.addStop("Saddar", 10);
    planner.addStop("Blue Area", 20);
    planner.addStop("Faisal Mosque", 30);
    planner.addStop("F-6 Markaz", 40);
}

void testAddRemoveMove() {
    TripPlanner planner;
    check(planner.getStopCount() == 0, "no stops at the start");
    fillStops(planner);
    check(planner.getStopCount() == 4, "four stops");
    check(namesInOrder(planner) == "Saddar,Blue Area,Faisal Mosque,F-6 Markaz", "stops in the order added");
    check(planner.getStop(2)->node == 30, "the node is kept");
    check(planner.getStop(4) == nullptr && planner.getStop(-1) == nullptr, "bad index gives nothing");

    check(planner.moveStop(3, 1), "move the last stop to second place");
    check(namesInOrder(planner) == "Saddar,F-6 Markaz,Blue Area,Faisal Mosque", "after moving");
    check(planner.moveStop(2, 2), "moving a stop to its own place is fine");
    check(!planner.moveStop(0, 4) && !planner.moveStop(-1, 1), "bad move indexes are refused");

    check(planner.removeStop(2), "remove Blue Area");
    check(namesInOrder(planner) == "Saddar,F-6 Markaz,Faisal Mosque", "after removing");
    check(!planner.removeStop(3) && !planner.removeStop(-1), "bad remove indexes are refused");
}

void testStopLimit() {
    TripPlanner planner;
    for (int i = 0; i < MAX_STOPS; i++) {
        check(planner.addStop("Stop " + to_string(i), i), "stop fits");
    }
    check(!planner.addStop("One too many", 99), "the ninth stop is refused");
    check(planner.getStopCount() == MAX_STOPS, "still eight stops");
}

void testUndo() {
    TripPlanner planner;
    check(!planner.undo(), "nothing to undo at the start");
    fillStops(planner);
    check(planner.getUndoCount() == 4, "four adds can be undone");

    planner.moveStop(0, 3);
    planner.removeStop(1);
    check(namesInOrder(planner) == "Blue Area,F-6 Markaz,Saddar", "after a move and a remove");
    check(planner.getUndoCount() == 6, "six actions");

    check(planner.undo(), "undo the remove");
    check(namesInOrder(planner) == "Blue Area,Faisal Mosque,F-6 Markaz,Saddar", "the removed stop is back where it was");
    check(planner.getStopCount() == 4, "four stops again");
}

void testUndoGoesBackStepByStep() {
    TripPlanner planner;
    planner.addStop("A", 1);
    string afterOne = namesInOrder(planner);
    planner.addStop("B", 2);
    string afterTwo = namesInOrder(planner);
    planner.addStop("C", 3);
    string afterThree = namesInOrder(planner);
    planner.moveStop(0, 2);
    string afterMove = namesInOrder(planner);
    planner.removeStop(1);
    string afterRemove = namesInOrder(planner);

    check(afterRemove == "B,A" && afterMove == "B,C,A", "the steps went as planned");
    check(planner.undo() && namesInOrder(planner) == afterMove, "undo the remove");
    check(planner.undo() && namesInOrder(planner) == afterThree, "undo the move");
    check(planner.undo() && namesInOrder(planner) == afterTwo, "undo the third add");
    check(planner.undo() && namesInOrder(planner) == afterOne, "undo the second add");
    check(planner.undo() && planner.getStopCount() == 0, "undo the first add");
    check(!planner.undo(), "nothing more to undo");
}

void testClear() {
    TripPlanner planner;
    fillStops(planner);
    planner.clearStops();
    check(planner.getStopCount() == 0, "no stops after clear");
    check(planner.getUndoCount() == 0 && !planner.undo(), "the undo history is cleared too");
    check(planner.addStop("New", 1) && planner.getStopCount() == 1, "the planner works after clear");
}

void testBestOrderOnALine() {
    double positions[] = {0, 10, 30, 20, 40};
    double distances[MAX_STOPS][MAX_STOPS];
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            double d = positions[i] - positions[j];
            if (d < 0) {
                d = -d;
            }
            distances[i][j] = d;
        }
    }

    TripPlanner planner;
    int order[MAX_STOPS];
    double length = 0;
    check(planner.bestOrderFor(distances, 5, false, order, length), "an order is found");
    check(nearlyEqual(length, 40), "the best open trip is 40");
    check(order[0] == 0 && order[1] == 1 && order[2] == 3 && order[3] == 2 && order[4] == 4, "stops are visited from near to far");

    check(planner.bestOrderFor(distances, 5, true, order, length), "an order for a round trip is found");
    check(nearlyEqual(length, 80), "the best round trip is 80");
    check(order[0] == 0, "the first stop stays first");
}

void testOneWayDistances() {
    double distances[MAX_STOPS][MAX_STOPS];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            distances[i][j] = 100;
        }
        distances[i][i] = 0;
    }
    distances[0][1] = 5;
    distances[1][2] = 5;
    distances[2][0] = 5;
    distances[0][2] = 50;
    distances[2][1] = 50;
    distances[1][0] = 50;

    TripPlanner planner;
    int order[MAX_STOPS];
    double length = 0;
    check(planner.bestOrderFor(distances, 3, false, order, length), "order found with different distances each way");
    check(nearlyEqual(length, 10) && order[1] == 1 && order[2] == 2, "the cheap direction is used");
    check(planner.bestOrderFor(distances, 3, true, order, length) && nearlyEqual(length, 15), "round trip uses the cheap loop");
}

void testUnreachableStops() {
    double distances[MAX_STOPS][MAX_STOPS];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            distances[i][j] = 10;
        }
        distances[i][i] = 0;
    }
    for (int i = 0; i < 4; i++) {
        if (i != 3) {
            distances[i][3] = NO_ROUTE;
        }
    }

    TripPlanner planner;
    int order[MAX_STOPS];
    double length = 0;
    check(!planner.bestOrderFor(distances, 4, false, order, length), "no order when a stop cannot be reached");

    distances[0][3] = 10;
    check(planner.bestOrderFor(distances, 4, false, order, length), "an order exists when one road leads to it");
    check(order[1] == 3, "the hard to reach stop must come right after the start");
    check(nearlyEqual(length, 30), "the trip is 30 long");
    check(planner.bestOrderFor(distances, 4, true, order, length) && nearlyEqual(length, 40), "the round trip is 40 long");
}

void testSmallCounts() {
    double distances[MAX_STOPS][MAX_STOPS];
    for (int i = 0; i < MAX_STOPS; i++) {
        for (int j = 0; j < MAX_STOPS; j++) {
            distances[i][j] = 7;
        }
        distances[i][i] = 0;
    }
    TripPlanner planner;
    int order[MAX_STOPS];
    double length = -1;
    check(planner.bestOrderFor(distances, 1, false, order, length) && length == 0 && order[0] == 0, "one stop needs no travel");
    check(planner.bestOrderFor(distances, 2, false, order, length) && nearlyEqual(length, 7), "two stops");
    check(planner.bestOrderFor(distances, 2, true, order, length) && nearlyEqual(length, 14), "two stops and back");
    check(!planner.bestOrderFor(distances, 0, false, order, length), "zero stops");
    check(!planner.bestOrderFor(distances, MAX_STOPS + 1, false, order, length), "too many stops");
}

double slowBest(double distances[MAX_STOPS][MAX_STOPS], int count, int position, int* order, bool* used, double lengthSoFar, bool back) {
    if (position == count) {
        if (back) {
            return lengthSoFar + distances[order[count - 1]][0];
        }
        return lengthSoFar;
    }
    double best = 1e18;
    for (int i = 1; i < count; i++) {
        if (!used[i]) {
            used[i] = true;
            order[position] = i;
            double total = slowBest(distances, count, position + 1, order, used, lengthSoFar + distances[order[position - 1]][i], back);
            if (total < best) {
                best = total;
            }
            used[i] = false;
        }
    }
    return best;
}

void testAgainstSlowSearch() {
    long long seed = 4321;
    bool allMatch = true;
    for (int round = 0; round < 60; round++) {
        int count = 2 + nextRandom(seed, 6);
        double distances[MAX_STOPS][MAX_STOPS];
        for (int i = 0; i < count; i++) {
            for (int j = 0; j < count; j++) {
                distances[i][j] = 1 + nextRandom(seed, 100);
            }
            distances[i][i] = 0;
        }
        bool back = round % 2 == 0;

        int slowOrder[MAX_STOPS];
        bool used[MAX_STOPS];
        for (int i = 0; i < MAX_STOPS; i++) {
            used[i] = false;
        }
        slowOrder[0] = 0;
        used[0] = true;
        double expected = slowBest(distances, count, 1, slowOrder, used, 0, back);

        TripPlanner planner;
        int order[MAX_STOPS];
        double length = 0;
        if (!planner.bestOrderFor(distances, count, back, order, length) || !nearlyEqual(length, expected)) {
            allMatch = false;
        }

        double walked = 0;
        for (int i = 0; i + 1 < count; i++) {
            walked = walked + distances[order[i]][order[i + 1]];
        }
        if (back) {
            walked = walked + distances[order[count - 1]][0];
        }
        if (!nearlyEqual(walked, length)) {
            allMatch = false;
        }
    }
    check(allMatch, "60 random trips match the slow search and the length of the order found");
}

void testOptimizeWithRouter() {
    Graph g;
    for (int i = 0; i < 9; i++) {
        g.addNode(100 + i, 33.0, 73.0 + i * 0.01);
    }
    for (int i = 0; i + 1 < 9; i++) {
        g.addEdge(i, i + 1, 1.0, 2.0, "line", false);
    }
    g.addNode(999, 40.0, 80.0);
    Router router(g);

    TripPlanner planner;
    planner.addStop("Start", 0);
    planner.addStop("Far", 8);
    planner.addStop("Near", 2);
    planner.addStop("Middle", 5);

    double before = planner.routeLength(router, false);
    check(nearlyEqual(before, 8 + 6 + 3), "the order as added is 17 km long");

    double km = 0;
    check(planner.optimize(router, false, km), "the stops are optimised");
    check(nearlyEqual(km, 8), "the best open trip is 8 km");
    check(namesInOrder(planner) == "Start,Near,Middle,Far", "stops in order along the line");
    check(nearlyEqual(planner.routeLength(router, false), 8), "routeLength agrees");

    check(planner.undo(), "the optimisation can be undone");
    check(namesInOrder(planner) == "Start,Far,Near,Middle", "the old order is back");

    check(planner.optimize(router, true, km), "a round trip is optimised");
    check(nearlyEqual(km, 16), "the best round trip is 16 km");
    check(planner.getStop(0)->name == "Start", "the start stays first");
    check(nearlyEqual(planner.routeLength(router, true), 16), "routeLength agrees for the round trip");
}

void testOptimizeFailures() {
    Graph g;
    for (int i = 0; i < 3; i++) {
        g.addNode(100 + i, 33.0, 73.0 + i * 0.01);
    }
    g.addEdge(0, 1, 1, 1, "line", false);
    g.addNode(999, 40.0, 80.0);
    Router router(g);

    TripPlanner planner;
    double km = -1;
    check(!planner.optimize(router, false, km), "no stops cannot be optimised");
    planner.addStop("Start", 0);
    check(!planner.optimize(router, false, km), "one stop cannot be optimised");

    planner.addStop("Island", 3);
    planner.addStop("Next", 1);
    check(!planner.optimize(router, false, km), "an island stop cannot be reached");
    check(namesInOrder(planner) == "Start,Island,Next", "a failed optimisation leaves the order alone");
    check(planner.getUndoCount() == 3, "and adds nothing to the undo history");
    check(planner.routeLength(router, false) == -1, "routeLength says -1 when a stop cannot be reached");
}

int main() {
    testAddRemoveMove();
    testStopLimit();
    testUndo();
    testUndoGoesBackStepByStep();
    testClear();
    testBestOrderOnALine();
    testOneWayDistances();
    testUnreachableStops();
    testSmallCounts();
    testAgainstSlowSearch();
    testOptimizeWithRouter();
    testOptimizeFailures();

    if (failures == 0) {
        cout << "test_trip_planner: all passed" << endl;
        return 0;
    }
    cout << "test_trip_planner: " << failures << " failed" << endl;
    return 1;
}
