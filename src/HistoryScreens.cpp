#include <iostream>
#include "HistoryScreens.h"
#include "Console.h"

void saveTripRecord(AppState& app, const string& from, const string& to, double km, double minutes) {
    app.history.addTrip(app.currentUser, from, to, km, minutes, todayDate());
    if (app.history.saveToFile(app.tripsFile)) {
        cout << "Trip saved to your history" << endl;
    } else {
        cout << "Trip kept in memory, but " << app.tripsFile << " could not be written" << endl;
    }
}

void showTrips(AppState& app) {
    Trip trips[200];
    int total = app.history.getTripsFor(app.currentUser, trips, 200);
    cout << endl << "--- Trip history for " << app.currentUser << " (" << total << ") ---" << endl;
    if (total == 0) {
        cout << "No saved trips" << endl;
    }
    for (int i = 0; i < total; i++) {
        cout << "  " << i + 1 << ". " << trips[i].date << "  " << trips[i].from << " -> " << trips[i].to
             << "  " << trips[i].distanceKm << " km, " << trips[i].timeMin << " min" << endl;
    }
}

void historyScreen(AppState& app) {
    while (true) {
        showTrips(app);
        cout << "1. Delete one trip" << endl;
        cout << "2. Delete all my trips" << endl;
        cout << "0. Back" << endl;
        int choice;
        if (!readNumber("Choose: ", 0, 2, choice)) {
            return;
        }
        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            int total = app.history.countFor(app.currentUser);
            if (total == 0) {
                continue;
            }
            int number;
            if (!readNumber("Trip number (0 to cancel): ", 0, total, number)) {
                return;
            }
            if (number > 0 && app.history.deleteTrip(app.currentUser, number)) {
                app.history.saveToFile(app.tripsFile);
                cout << "Trip deleted" << endl;
            }
        } else {
            int sure;
            if (!readNumber("Delete everything? 1 = yes, 0 = no: ", 0, 1, sure)) {
                return;
            }
            if (sure == 1) {
                int removed = app.history.deleteAllFor(app.currentUser);
                app.history.saveToFile(app.tripsFile);
                cout << removed << " trips deleted" << endl;
            }
        }
    }
}

void recentSearchesScreen(AppState& app) {
    string items[10];
    int total = app.recent.getAll(items, 10);
    cout << endl << "--- Recent searches (newest first) ---" << endl;
    if (total == 0) {
        cout << "Nothing searched yet" << endl;
    }
    for (int i = 0; i < total; i++) {
        cout << "  " << i + 1 << ". " << items[i] << endl;
    }
}
