#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include "MapScreens.h"
#include "MapStats.h"
#include "Utils.h"
#include "Console.h"
#include "HistoryScreens.h"

void updateCentre(AppState& app) {
    MapStats stats = calculateStats(app.navigator->getGraph());
    app.centreLat = (stats.minLat + stats.maxLat) / 2;
    app.centreLon = (stats.minLon + stats.maxLon) / 2;
}

bool readCoordinates(const string& text, double& lat, double& lon) {
    string cleaned = "";
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] == ',') {
            cleaned = cleaned + ' ';
        } else {
            cleaned = cleaned + text[i];
        }
    }
    string parts[3];
    int count = 0;
    string current = "";
    for (int i = 0; i <= (int)cleaned.length(); i++) {
        if (i == (int)cleaned.length() || cleaned[i] == ' ') {
            if (current != "") {
                if (count < 3) {
                    parts[count] = current;
                }
                count++;
                current = "";
            }
        } else {
            current = current + cleaned[i];
        }
    }
    if (count != 2) {
        return false;
    }
    for (int p = 0; p < 2; p++) {
        for (int i = 0; i < (int)parts[p].length(); i++) {
            char c = parts[p][i];
            if (!((c >= '0' && c <= '9') || c == '.' || c == '-')) {
                return false;
            }
        }
    }
    lat = atof(parts[0].c_str());
    lon = atof(parts[1].c_str());
    return lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180;
}

bool chooseLocation(AppState& app, const string& label, string& name, int& node) {
    while (true) {
        string text;
        if (!readLine(label + " (name, or 'lat lon', blank to cancel): ", text)) {
            return false;
        }
        if (text == "") {
            return false;
        }
        app.recent.add(text);

        char first = text[0];
        if ((first >= '0' && first <= '9') || first == '-') {
            double lat;
            double lon;
            if (readCoordinates(text, lat, lon)) {
                double km = 0;
                node = app.navigator->nearestNode(lat, lon, &km);
                if (node < 0) {
                    cout << "No road found near that point" << endl;
                    continue;
                }
                name = "Point " + text;
                cout << "Snapped to the nearest road node " << node << ", " << km * 1000 << " m away" << endl;
                return true;
            }
            cout << "Write coordinates like: 33.6844 73.0479" << endl;
            continue;
        }

        PlaceMatch matches[8];
        int found = app.navigator->searchPlaces(text, app.centreLat, app.centreLon, matches, 8);
        if (found == 0) {
            cout << "No road found starting with '" << text << "'" << endl;
            continue;
        }
        for (int i = 0; i < found; i++) {
            cout << "  " << i + 1 << ". " << matches[i].name << " (" << matches[i].distanceKm << " km from centre)" << endl;
        }
        int pick;
        if (!readNumber("Pick a number (0 to search again): ", 0, found, pick)) {
            return false;
        }
        if (pick > 0) {
            name = matches[pick - 1].name;
            node = matches[pick - 1].node;
            return true;
        }
    }
}

void searchScreen(AppState& app) {
    cout << endl << "--- Search places ---" << endl;
    string text;
    if (!readLine("Type the start of a road name: ", text)) {
        return;
    }
    app.recent.add(text);
    PlaceMatch matches[10];
    int found = app.navigator->searchPlaces(text, app.centreLat, app.centreLon, matches, 10);
    if (found == 0) {
        cout << "No matches" << endl;
        return;
    }
    for (int i = 0; i < found; i++) {
        const Node* point = app.navigator->getGraph().getNode(matches[i].node);
        cout << "  " << i + 1 << ". " << matches[i].name << "  node " << matches[i].node << "  (";
        cout.precision(5);
        cout << point->lat << ", " << point->lon;
        cout.precision(2);
        cout << ")  " << matches[i].distanceKm << " km from centre" << endl;
    }
}

void printLegSteps(AppState& app, const PathResult& route) {
    RouteStep steps[300];
    int stepCount = app.navigator->getRouteSteps(route, steps, 300);
    for (int i = 0; i < stepCount; i++) {
        cout << "    " << steps[i].road << " for " << steps[i].km << " km" << endl;
    }
}

bool exportGeoJson(AppState& app, const string& fileName, PathResult routes[], string names[], int count) {
    ofstream file(fileName.c_str());
    if (!file.is_open()) {
        return false;
    }
    file.setf(ios::fixed);
    file.precision(6);
    file << "{\"type\":\"FeatureCollection\",\"features\":[" << endl;
    for (int r = 0; r < count; r++) {
        string clean = "";
        for (int i = 0; i < (int)names[r].length(); i++) {
            char c = names[r][i];
            if (c != '"' && c != '\\' && c != '\n' && c != '\r') {
                clean = clean + c;
            }
        }
        file << "{\"type\":\"Feature\",\"properties\":{\"name\":\"" << clean << "\",\"km\":"
             << routes[r].totalDistanceKm << ",\"min\":" << routes[r].totalTimeMin
             << "},\"geometry\":{\"type\":\"LineString\",\"coordinates\":[";
        for (int i = 0; i < routes[r].nodeCount; i++) {
            const Node* point = app.navigator->getGraph().getNode(routes[r].nodes[i]);
            if (i > 0) {
                file << ",";
            }
            file << "[" << point->lon << "," << point->lat << "]";
        }
        file << "]}}";
        if (r + 1 < count) {
            file << ",";
        }
        file << endl;
    }
    file << "]}" << endl;
    file.close();
    return true;
}

void offerExport(AppState& app, PathResult routes[], string names[], int count) {
    int choice;
    if (!readNumber("Export to GeoJSON for the map viewer? 1 = yes, 0 = no: ", 0, 1, choice)) {
        return;
    }
    if (choice == 1) {
        if (exportGeoJson(app, "route.geojson", routes, names, count)) {
            cout << "Saved route.geojson. Open viewer.html in a browser and choose that file" << endl;
        } else {
            cout << "Could not write route.geojson" << endl;
        }
    }
}

void routeScreen(AppState& app) {
    cout << endl << "--- Find a route ---" << endl;
    string fromName;
    string toName;
    int fromNode;
    int toNode;
    if (!chooseLocation(app, "From", fromName, fromNode)) {
        return;
    }
    if (!chooseLocation(app, "To", toName, toNode)) {
        return;
    }
    if (fromNode == toNode) {
        cout << "Start and destination are the same place" << endl;
        return;
    }
    int algorithm;
    int metricChoice;
    if (!readNumber("Algorithm: 1 = Dijkstra, 2 = A*: ", 1, 2, algorithm)) {
        return;
    }
    if (!readNumber("Route type: 1 = shortest, 2 = fastest: ", 1, 2, metricChoice)) {
        return;
    }
    Metric metric = BY_DISTANCE;
    if (metricChoice == 2) {
        metric = BY_TIME;
    }

    PathResult route;
    bool found;
    const Router* router = app.navigator->getRouter();
    if (algorithm == 1) {
        found = router->dijkstra(fromNode, toNode, route, metric);
    } else {
        found = router->aStar(fromNode, toNode, route, metric);
    }
    if (!found) {
        cout << "No route found between " << fromName << " and " << toName << endl;
        return;
    }
    cout << endl << "Route from " << fromName << " to " << toName << endl;
    cout << "Distance: " << route.totalDistanceKm << " km" << endl;
    cout << "Estimated time: " << route.totalTimeMin << " min" << endl;
    cout << "Nodes explored: " << route.nodesVisited << endl;
    cout << "Roads to follow:" << endl;
    printLegSteps(app, route);

    string exportName[1];
    exportName[0] = fromName + " to " + toName;
    offerExport(app, &route, exportName, 1);

    int save;
    if (!readNumber("Save this trip to history? 1 = yes, 0 = no: ", 0, 1, save)) {
        return;
    }
    if (save == 1) {
        saveTripRecord(app, fromName, toName, route.totalDistanceKm, route.totalTimeMin);
    }
}

void showStops(AppState& app) {
    cout << endl << "--- Trip planner (" << app.planner.size() << " of " << MAX_STOPS << " stops) ---" << endl;
    for (int i = 0; i < app.planner.size(); i++) {
        Stop stop;
        app.planner.getStop(i, stop);
        cout << "  " << i + 1 << ". " << stop.name << endl;
    }
    if (app.planner.size() == 0) {
        cout << "  No stops yet" << endl;
    }
}

void showFullRoute(AppState& app) {
    int count = app.planner.size();
    if (count < 2) {
        cout << "Add at least two stops first" << endl;
        return;
    }
    int back;
    if (!readNumber("Return to the first stop at the end? 1 = yes, 0 = no: ", 0, 1, back)) {
        return;
    }
    double totalKm = 0;
    double totalMin = 0;
    int legs = count - 1;
    if (back == 1) {
        legs = count;
    }
    PathResult legRoutes[MAX_STOPS];
    string legNames[MAX_STOPS];
    for (int i = 0; i < legs; i++) {
        Stop from;
        Stop to;
        app.planner.getStop(i, from);
        app.planner.getStop((i + 1) % count, to);
        PathResult& leg = legRoutes[i];
        legNames[i] = from.name + " to " + to.name;
        if (!app.navigator->route(from.node, to.node, leg, BY_DISTANCE)) {
            cout << "No route between " << from.name << " and " << to.name << endl;
            return;
        }
        cout << "Leg " << i + 1 << ": " << from.name << " -> " << to.name << ", "
             << leg.totalDistanceKm << " km, " << leg.totalTimeMin << " min" << endl;
        printLegSteps(app, leg);
        totalKm = totalKm + leg.totalDistanceKm;
        totalMin = totalMin + leg.totalTimeMin;
    }
    cout << "Total trip: " << totalKm << " km, " << totalMin << " min" << endl;
    offerExport(app, legRoutes, legNames, legs);
    int save;
    if (!readNumber("Save this trip to history? 1 = yes, 0 = no: ", 0, 1, save)) {
        return;
    }
    if (save == 1) {
        Stop first;
        Stop last;
        app.planner.getStop(0, first);
        app.planner.getStop(count - 1, last);
        if (back == 1) {
            last = first;
        }
        saveTripRecord(app, first.name, last.name, totalKm, totalMin);
    }
}

void tripPlannerScreen(AppState& app) {
    while (true) {
        showStops(app);
        cout << "1. Add stop" << endl;
        cout << "2. Remove stop" << endl;
        cout << "3. Move stop" << endl;
        cout << "4. Undo last change" << endl;
        cout << "5. Best visiting order" << endl;
        cout << "6. Show full route" << endl;
        cout << "7. Clear all stops" << endl;
        cout << "0. Back" << endl;
        int choice;
        if (!readNumber("Choose: ", 0, 7, choice)) {
            return;
        }
        int count = app.planner.size();
        if (choice == 0) {
            return;
        } else if (choice == 1) {
            if (count >= MAX_STOPS) {
                cout << "A trip can have at most " << MAX_STOPS << " stops" << endl;
                continue;
            }
            string name;
            int node;
            if (chooseLocation(app, "Stop", name, node)) {
                app.planner.addStop(name, node);
            }
        } else if (choice == 2) {
            if (count == 0) {
                continue;
            }
            int number;
            if (!readNumber("Stop number to remove (0 to cancel): ", 0, count, number)) {
                return;
            }
            if (number > 0) {
                app.planner.removeStop(number - 1);
            }
        } else if (choice == 3) {
            if (count < 2) {
                cout << "Need at least two stops" << endl;
                continue;
            }
            int from;
            int to;
            if (!readNumber("Move which stop (0 to cancel): ", 0, count, from)) {
                return;
            }
            if (from == 0) {
                continue;
            }
            if (!readNumber("To which position: ", 1, count, to)) {
                return;
            }
            app.planner.moveStop(from - 1, to - 1);
        } else if (choice == 4) {
            if (app.planner.undo()) {
                cout << "Last change undone" << endl;
            } else {
                cout << "Nothing to undo" << endl;
            }
        } else if (choice == 5) {
            if (count < 3) {
                cout << "Need at least three stops" << endl;
                continue;
            }
            int back;
            if (!readNumber("Return to the first stop? 1 = yes, 0 = no: ", 0, 1, back)) {
                return;
            }
            double km = 0;
            if (app.planner.optimize(*app.navigator->getRouter(), back == 1, km)) {
                cout << "Stops reordered. Shortest total distance: " << km << " km" << endl;
            } else {
                cout << "Could not reorder: some stops are not connected by road" << endl;
            }
        } else if (choice == 6) {
            showFullRoute(app);
        } else {
            app.planner.clear();
            cout << "Planner cleared" << endl;
        }
    }
}

void closeRoadScreen(AppState& app, bool close) {
    string name;
    string label = close ? "Road name to close: " : "Road name to reopen: ";
    if (!readLine(label, name)) {
        return;
    }
    if (name == "") {
        return;
    }
    int changed = app.navigator->setRoadsClosed(name, close);
    if (changed == 0) {
        cout << "No road segments named '" << name << "'" << endl;
    } else if (close) {
        cout << changed << " road segments closed. Routes will avoid them" << endl;
    } else {
        cout << changed << " road segments reopened" << endl;
    }
}

void statsScreen(AppState& app) {
    cout << endl << "--- Map statistics ---" << endl;
    MapStats stats = calculateStats(app.navigator->getGraph());
    printStats(stats);
    cout.precision(2);
    cout << "Main road network: " << app.navigator->getMainNetworkSize() << " nodes" << endl;
    cout << "Searchable named roads: " << app.navigator->getPlaceCount() << endl;
}

double elapsedMs(clock_t start) {
    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

void performanceScreen(AppState& app) {
    cout << endl << "--- Performance analysis ---" << endl;
    PlaceMatch matches[60];
    int found = app.navigator->searchPlaces("", app.centreLat, app.centreLon, matches, 60);
    if (found < 2) {
        cout << "Not enough roads to test" << endl;
        return;
    }
    const Router* router = app.navigator->getRouter();
    int tests = 40;
    int done = 0;
    long long dijkstraNodes = 0;
    long long astarNodes = 0;
    double dijkstraMs = 0;
    double astarMs = 0;
    srand(7);
    for (int i = 0; i < tests; i++) {
        int a = matches[rand() % found].node;
        int b = matches[rand() % found].node;
        if (a == b) {
            continue;
        }
        PathResult first;
        PathResult second;
        clock_t start = clock();
        bool okFirst = router->dijkstra(a, b, first, BY_DISTANCE);
        dijkstraMs = dijkstraMs + elapsedMs(start);
        start = clock();
        bool okSecond = router->aStar(a, b, second, BY_DISTANCE);
        astarMs = astarMs + elapsedMs(start);
        if (okFirst && okSecond) {
            dijkstraNodes = dijkstraNodes + first.nodesVisited;
            astarNodes = astarNodes + second.nodesVisited;
            done++;
        }
    }
    if (done == 0) {
        cout << "No routes could be tested" << endl;
        return;
    }
    cout << "Routes tested: " << done << endl;
    cout << "Dijkstra: " << dijkstraMs << " ms total, " << dijkstraNodes / done << " nodes explored per route" << endl;
    cout << "A*:       " << astarMs << " ms total, " << astarNodes / done << " nodes explored per route" << endl;

    MapStats stats = calculateStats(app.navigator->getGraph());
    int queries = 300;
    double* lats = new double[queries];
    double* lons = new double[queries];
    for (int i = 0; i < queries; i++) {
        lats[i] = stats.minLat + (stats.maxLat - stats.minLat) * (rand() % 1000) / 1000.0;
        lons[i] = stats.minLon + (stats.maxLon - stats.minLon) * (rand() % 1000) / 1000.0;
    }
    clock_t start = clock();
    long long checksum = 0;
    for (int i = 0; i < queries; i++) {
        checksum = checksum + app.navigator->nearestNode(lats[i], lons[i]);
    }
    double treeMs = elapsedMs(start);

    const Graph& graph = app.navigator->getGraph();
    int total = graph.getNodeCount();
    start = clock();
    for (int i = 0; i < queries; i++) {
        int best = -1;
        double bestKm = 1e18;
        for (int n = 0; n < total; n++) {
            const Node* point = graph.getNode(n);
            double km = Utils::haversineKm(lats[i], lons[i], point->lat, point->lon);
            if (km < bestKm) {
                bestKm = km;
                best = n;
            }
        }
        checksum = checksum + best * 0;
    }
    double scanMs = elapsedMs(start);
    cout << queries << " nearest-node lookups: KD-tree " << treeMs << " ms, linear scan " << scanMs << " ms" << endl;
    delete[] lats;
    delete[] lons;
    if (checksum < 0) {
        cout << endl;
    }
}

void reloadMapScreen(AppState& app) {
    string fileName;
    if (!readLine("Map file (blank = " + app.mapFile + "): ", fileName)) {
        return;
    }
    if (fileName == "") {
        fileName = app.mapFile;
    }
    Navigator* fresh = new Navigator();
    if (!fresh->loadMap(fileName)) {
        delete fresh;
        cout << "Could not load " << fileName << ". The current map is unchanged" << endl;
        return;
    }
    delete app.navigator;
    app.navigator = fresh;
    app.mapFile = fileName;
    app.planner.clear();
    updateCentre(app);
    cout << "Loaded " << fileName << ": " << app.navigator->getGraph().getNodeCount() << " nodes, "
         << app.navigator->getPlaceCount() << " named roads" << endl;
}
