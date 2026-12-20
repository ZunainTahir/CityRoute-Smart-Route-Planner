#pragma once
#include <string>
#include "Navigator.h"
#include "UserManager.h"
#include "TripHistory.h"
#include "RecentSearches.h"
#include "TripPlanner.h"
using namespace std;

struct AppState {
    Navigator* navigator;
    UserManager users;
    TripHistory history;
    RecentSearches recent;
    TripPlanner planner;
    string currentUser;
    string currentRole;
    string mapFile;
    string usersFile;
    string tripsFile;
    double centreLat;
    double centreLon;

    AppState() : recent(5) {
        navigator = nullptr;
        currentUser = "";
        currentRole = "";
        mapFile = "data/sample.osm";
        usersFile = "data/users.txt";
        tripsFile = "data/trips.txt";
        centreLat = 0;
        centreLon = 0;
    }

    AppState(const AppState&) = delete;
    AppState& operator=(const AppState&) = delete;
};
