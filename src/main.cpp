#include <iostream>
#include "AppState.h"
#include "MapScreens.h"
#include "Menus.h"
using namespace std;

int main(int argc, char* argv[]) {
    AppState app;
    if (argc > 1) {
        app.mapFile = argv[1];
    }

    app.navigator = new Navigator();
    if (!app.navigator->loadMap(app.mapFile)) {
        cout << "Could not open " << app.mapFile << endl;
        delete app.navigator;
        return 1;
    }
    updateCentre(app);

    cout.setf(ios::fixed);
    cout.precision(2);
    cout << "CityRoute - Smart Route Planner" << endl;
    cout << "Map: " << app.mapFile << " (" << app.navigator->getGraph().getNodeCount() << " nodes, "
         << app.navigator->getPlaceCount() << " named roads)" << endl;

    int loadedUsers = app.users.loadFromFile(app.usersFile);
    if (loadedUsers > 0) {
        cout << loadedUsers << " user accounts loaded" << endl;
    }
    app.history.loadFromFile(app.tripsFile);

    runApp(app);

    cout << "Goodbye" << endl;
    delete app.navigator;
    return 0;
}
