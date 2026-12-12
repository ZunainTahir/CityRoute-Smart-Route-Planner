#include <iostream>
#include <fstream>
#include <string>
#include "UserManager.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void fillManager(UserManager& manager) {
    manager.registerUser("Zunain", "secret1", ROLE_ADMIN);
    manager.registerUser("ali_khan", "pass1234", ROLE_COMMUTER);
    manager.registerUser("sara", "mypassword", ROLE_COMMUTER);
}

void testLogin() {
    UserManager manager;
    fillManager(manager);

    const User* user = manager.login("Zunain", "secret1");
    check(user != nullptr, "right password logs in");
    check(user != nullptr && user->role == ROLE_ADMIN, "logged in user has the admin role");
    check(manager.login("zunain", "secret1") != nullptr, "login ignores the case of the name");
    check(manager.login("ZUNAIN", "secret1") != nullptr, "login ignores the case of the name in capitals");
    check(manager.login("Zunain", "Secret1") == nullptr, "password is case sensitive");
    check(manager.login("Zunain", "wrong123") == nullptr, "wrong password fails");
    check(manager.login("Zunain", "") == nullptr, "empty password fails");
    check(manager.login("nobody", "secret1") == nullptr, "unknown user fails");
    check(manager.login("", "") == nullptr, "empty name and password fail");
    check(manager.login("ali_khan", "secret1") == nullptr, "another user's password does not work");
    check(manager.login("ali_khan", "pass1234") != nullptr, "the right password works for ali_khan");
}

void testRemoveUser() {
    UserManager manager;
    fillManager(manager);

    check(manager.removeUser("SARA"), "remove ignores the case of the name");
    check(manager.getUserCount() == 2, "two users left");
    check(!manager.hasUser("sara"), "sara is gone");
    check(manager.login("sara", "mypassword") == nullptr, "sara cannot log in any more");
    check(!manager.removeUser("sara"), "removing again fails");
    check(!manager.removeUser("nobody"), "removing an unknown user fails");
    check(manager.registerUser("sara", "newpass12", ROLE_COMMUTER) == REGISTER_OK, "the name can be used again");
    check(manager.login("sara", "newpass12") != nullptr, "and the new password works");
    check(manager.login("sara", "mypassword") == nullptr, "the old password does not");
}

void testListUsers() {
    UserManager manager;
    fillManager(manager);

    string names[10];
    int total = manager.listUsers(names, 10);
    check(total == 3, "three names listed");
    bool foundZunain = false;
    bool foundAli = false;
    bool foundSara = false;
    for (int i = 0; i < total; i++) {
        if (names[i] == "Zunain") foundZunain = true;
        if (names[i] == "ali_khan") foundAli = true;
        if (names[i] == "sara") foundSara = true;
    }
    check(foundZunain && foundAli && foundSara, "every name is in the list");

    string small[2];
    check(manager.listUsers(small, 2) == 2, "the list stops at the size of the array");
    check(manager.listUsers(small, 0) == 0, "size 0 lists nothing");

    UserManager empty;
    check(empty.listUsers(names, 10) == 0, "an empty manager lists nothing");
}

void testSaveAndLoad() {
    UserManager manager;
    fillManager(manager);
    check(manager.saveToFile("test_users.txt"), "users are saved");

    UserManager other;
    check(other.loadFromFile("test_users.txt") == 3, "three users are loaded");
    check(other.getUserCount() == 3, "three users in the new manager");
    check(other.getAdminCount() == 1, "the admin is still an admin");
    check(other.login("Zunain", "secret1") != nullptr, "the saved password still works");
    check(other.login("ali_khan", "pass1234") != nullptr, "the second saved password works");
    check(other.login("sara", "wrong") == nullptr, "a wrong password still fails");
    check(other.findUser("Zunain")->username == "Zunain", "the capital letter is kept");

    check(other.loadFromFile("test_users.txt") == 0, "loading the same file again adds nobody");
    check(other.getUserCount() == 3, "still three users");
}

void testLoadSkipsBadLines() {
    ofstream out("test_users_bad.txt");
    out << "good_user,12345,commuter" << endl;
    out << "no commas here" << endl;
    out << "only,one comma" << endl;
    out << "bad role,555,commuter" << endl;
    out << "boss_man,555,boss" << endl;
    out << "ab,555,commuter" << endl;
    out << "empty_hash,,commuter" << endl;
    out << "" << endl;
    out << "GOOD_USER,999,admin" << endl;
    out << "second_good,777,admin" << endl;
    out.close();

    UserManager manager;
    check(manager.loadFromFile("test_users_bad.txt") == 2, "only the two good lines are loaded");
    check(manager.hasUser("good_user") && manager.hasUser("second_good"), "both good users are there");
    check(manager.findUser("good_user")->role == ROLE_COMMUTER, "the first line wins over the duplicate");
    check(manager.getAdminCount() == 1, "one admin");
}

void testMissingAndBadPaths() {
    UserManager manager;
    check(manager.loadFromFile("this_file_is_not_here.txt") == -1, "missing file gives -1");
    fillManager(manager);
    check(!manager.saveToFile("no_such_folder/users.txt"), "saving into a missing folder fails");
    check(manager.getUserCount() == 3, "failed save does not change anything");
}

void testSavedFileIsNotPlainText() {
    UserManager manager;
    manager.registerUser("ali_khan", "pass1234", ROLE_COMMUTER);
    manager.saveToFile("test_users_plain.txt");

    ifstream in("test_users_plain.txt");
    string line;
    getline(in, line);
    in.close();
    check(line.find("pass1234") == string::npos, "the password is not written to the file");
    check(line.find("ali_khan") == 0, "the line starts with the username");
    check(line.find("commuter") != string::npos, "the line has the role");
}

int main() {
    testLogin();
    testRemoveUser();
    testListUsers();
    testSaveAndLoad();
    testLoadSkipsBadLines();
    testMissingAndBadPaths();
    testSavedFileIsNotPlainText();

    if (failures == 0) {
        cout << "test_user_login: all passed" << endl;
        return 0;
    }
    cout << "test_user_login: " << failures << " failed" << endl;
    return 1;
}
