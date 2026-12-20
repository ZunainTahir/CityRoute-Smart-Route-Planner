#include <iostream>
#include "Menus.h"
#include "AccountScreens.h"
#include "HistoryScreens.h"
#include "MapScreens.h"
#include "Console.h"

bool commuterMenu(AppState& app) {
    while (true) {
        cout << endl << "=== Commuter menu (" << app.currentUser << ") ===" << endl;
        cout << "1. Search places" << endl;
        cout << "2. Find a route" << endl;
        cout << "3. Multi-stop trip planner" << endl;
        cout << "4. Trip history" << endl;
        cout << "5. Recent searches" << endl;
        cout << "0. Logout" << endl;
        int choice;
        if (!readNumber("Choose: ", 0, 5, choice)) {
            return false;
        }
        if (choice == 0) {
            return true;
        } else if (choice == 1) {
            searchScreen(app);
        } else if (choice == 2) {
            routeScreen(app);
        } else if (choice == 3) {
            tripPlannerScreen(app);
        } else if (choice == 4) {
            historyScreen(app);
        } else {
            recentSearchesScreen(app);
        }
    }
}

bool adminMenu(AppState& app) {
    while (true) {
        cout << endl << "=== Administrator menu (" << app.currentUser << ") ===" << endl;
        cout << "1. Search places" << endl;
        cout << "2. Find a route" << endl;
        cout << "3. List users" << endl;
        cout << "4. Remove a user" << endl;
        cout << "5. Add an administrator" << endl;
        cout << "6. Close a road" << endl;
        cout << "7. Reopen a road" << endl;
        cout << "8. Map statistics" << endl;
        cout << "9. Performance analysis" << endl;
        cout << "10. Reload map file" << endl;
        cout << "0. Logout" << endl;
        int choice;
        if (!readNumber("Choose: ", 0, 10, choice)) {
            return false;
        }
        if (choice == 0) {
            return true;
        } else if (choice == 1) {
            searchScreen(app);
        } else if (choice == 2) {
            routeScreen(app);
        } else if (choice == 3) {
            listUsersScreen(app);
        } else if (choice == 4) {
            removeUserScreen(app);
        } else if (choice == 5) {
            addAdminScreen(app);
        } else if (choice == 6) {
            closeRoadScreen(app, true);
        } else if (choice == 7) {
            closeRoadScreen(app, false);
        } else if (choice == 8) {
            statsScreen(app);
        } else if (choice == 9) {
            performanceScreen(app);
        } else {
            reloadMapScreen(app);
        }
    }
}

void runApp(AppState& app) {
    while (true) {
        cout << endl << "=== CityRoute ===" << endl;
        cout << "1. Login" << endl;
        cout << "2. Register" << endl;
        cout << "0. Exit" << endl;
        int choice;
        if (!readNumber("Choose: ", 0, 2, choice)) {
            return;
        }
        if (choice == 0) {
            return;
        }
        if (choice == 2) {
            registerScreen(app);
            continue;
        }
        if (!loginScreen(app)) {
            if (cin.eof()) {
                return;
            }
            continue;
        }
        bool again;
        if (app.currentRole == ROLE_ADMIN) {
            again = adminMenu(app);
        } else {
            again = commuterMenu(app);
        }
        app.currentUser = "";
        app.currentRole = "";
        app.planner.clear();
        app.recent.clear();
        if (!again) {
            return;
        }
        cout << "Logged out" << endl;
    }
}
