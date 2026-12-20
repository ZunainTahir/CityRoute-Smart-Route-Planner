#include <iostream>
#include "AccountScreens.h"
#include "Console.h"

void printRegisterResult(int code) {
    if (code == REGISTER_OK) {
        cout << "Account created" << endl;
    } else if (code == REGISTER_BAD_USERNAME) {
        cout << "Username must be 3 to 20 letters, digits or underscores" << endl;
    } else if (code == REGISTER_BAD_PASSWORD) {
        cout << "Password must be at least 6 characters" << endl;
    } else if (code == REGISTER_NAME_TAKEN) {
        cout << "That username is already taken" << endl;
    } else {
        cout << "Invalid role" << endl;
    }
}

void registerScreen(AppState& app) {
    string username;
    string password;
    cout << endl << "--- Register ---" << endl;
    string role = ROLE_COMMUTER;
    if (app.users.getUserCount() == 0) {
        role = ROLE_ADMIN;
        cout << "No accounts exist yet, so this first account will be the administrator" << endl;
    }
    if (!readLine("Username: ", username)) {
        return;
    }
    if (!readLine("Password: ", password)) {
        return;
    }
    int code = app.users.registerUser(username, password, role);
    printRegisterResult(code);
    if (code == REGISTER_OK) {
        if (!app.users.saveToFile(app.usersFile)) {
            cout << "Warning: could not save " << app.usersFile << endl;
        }
    }
}

bool loginScreen(AppState& app) {
    cout << endl << "--- Login ---" << endl;
    for (int attempt = 0; attempt < 3; attempt++) {
        string username;
        string password;
        if (!readLine("Username: ", username)) {
            return false;
        }
        if (!readLine("Password: ", password)) {
            return false;
        }
        const User* user = app.users.login(username, password);
        if (user != nullptr) {
            app.currentUser = user->username;
            app.currentRole = user->role;
            cout << "Welcome, " << app.currentUser << " (" << app.currentRole << ")" << endl;
            return true;
        }
        cout << "Wrong username or password" << endl;
    }
    cout << "Too many failed attempts" << endl;
    return false;
}

void listUsersScreen(AppState& app) {
    string names[200];
    int total = app.users.listUsers(names, 200);
    cout << endl << "--- Registered users (" << app.users.getUserCount() << ") ---" << endl;
    for (int i = 0; i < total; i++) {
        const User* user = app.users.findUser(names[i]);
        cout << "  " << i + 1 << ". " << names[i] << " [" << user->role << "], trips: "
             << app.history.countFor(names[i]) << endl;
    }
}

void removeUserScreen(AppState& app) {
    string username;
    if (!readLine("Username to remove: ", username)) {
        return;
    }
    const User* user = app.users.findUser(username);
    if (user == nullptr) {
        cout << "No such user" << endl;
        return;
    }
    if (lowerOf(username) == lowerOf(app.currentUser)) {
        cout << "You cannot remove your own account" << endl;
        return;
    }
    if (user->role == ROLE_ADMIN && app.users.getAdminCount() <= 1) {
        cout << "Cannot remove the last administrator" << endl;
        return;
    }
    string name = user->username;
    app.users.removeUser(name);
    int removed = app.history.deleteAllFor(name);
    app.users.saveToFile(app.usersFile);
    app.history.saveToFile(app.tripsFile);
    cout << "Removed " << name << " and " << removed << " saved trips" << endl;
}

void addAdminScreen(AppState& app) {
    string username;
    string password;
    if (!readLine("New admin username: ", username)) {
        return;
    }
    if (!readLine("New admin password: ", password)) {
        return;
    }
    int code = app.users.registerUser(username, password, ROLE_ADMIN);
    printRegisterResult(code);
    if (code == REGISTER_OK) {
        app.users.saveToFile(app.usersFile);
    }
}
