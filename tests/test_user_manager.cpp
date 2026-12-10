#include <iostream>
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

void testRegisterAndFind() {
    UserManager manager;
    check(manager.getUserCount() == 0, "starts with no users");

    check(manager.registerUser("Zunain", "secret1", ROLE_ADMIN) == REGISTER_OK, "register an admin");
    check(manager.registerUser("ali_khan", "pass1234", ROLE_COMMUTER) == REGISTER_OK, "register a commuter");
    check(manager.getUserCount() == 2, "two users");
    check(manager.getAdminCount() == 1, "one admin");

    const User* user = manager.findUser("Zunain");
    check(user != nullptr, "found Zunain");
    check(user->username == "Zunain", "username keeps its capital letter");
    check(user->role == ROLE_ADMIN, "role is admin");
    check(manager.findUser("nobody") == nullptr, "unknown user is not found");
    check(manager.hasUser("ali_khan"), "hasUser finds ali_khan");
    check(!manager.hasUser("nobody"), "hasUser does not find nobody");
}

void testNamesAreNotCaseSensitive() {
    UserManager manager;
    manager.registerUser("Zunain", "secret1", ROLE_ADMIN);
    check(manager.registerUser("Zunain", "other123", ROLE_COMMUTER) == REGISTER_NAME_TAKEN, "same name is taken");
    check(manager.registerUser("ZUNAIN", "other123", ROLE_COMMUTER) == REGISTER_NAME_TAKEN, "same name in capitals is taken");
    check(manager.hasUser("zunain"), "lookup ignores case");
    check(manager.findUser("zUnAiN")->username == "Zunain", "find ignores case");
    check(manager.getUserCount() == 1, "still one user");
}

void testBadUsernames() {
    UserManager manager;
    check(manager.registerUser("", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "empty name");
    check(manager.registerUser("ab", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "name too short");
    check(manager.registerUser("abcdefghijklmnopqrstu", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "name too long");
    check(manager.registerUser("ali khan", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "name with a space");
    check(manager.registerUser("ali-khan", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "name with a dash");
    check(manager.registerUser("ali@khan", "secret1", ROLE_COMMUTER) == REGISTER_BAD_USERNAME, "name with an at sign");
    check(manager.registerUser("abc", "secret1", ROLE_COMMUTER) == REGISTER_OK, "three letters is fine");
    check(manager.registerUser("abcdefghijklmnopqrst", "secret1", ROLE_COMMUTER) == REGISTER_OK, "twenty letters is fine");
    check(manager.registerUser("user_42", "secret1", ROLE_COMMUTER) == REGISTER_OK, "digits and underscore are fine");
    check(manager.getUserCount() == 3, "only the good names were added");
}

void testBadPasswordsAndRoles() {
    UserManager manager;
    check(manager.registerUser("ali", "", ROLE_COMMUTER) == REGISTER_BAD_PASSWORD, "empty password");
    check(manager.registerUser("ali", "12345", ROLE_COMMUTER) == REGISTER_BAD_PASSWORD, "password too short");
    check(manager.registerUser("ali", "123456", ROLE_COMMUTER) == REGISTER_OK, "six characters is fine");
    check(manager.registerUser("sara", "secret1", "boss") == REGISTER_BAD_ROLE, "unknown role");
    check(manager.registerUser("sara", "secret1", "") == REGISTER_BAD_ROLE, "empty role");
    check(manager.registerUser("sara", "secret1", "Admin") == REGISTER_BAD_ROLE, "role must be written in small letters");
    check(manager.getUserCount() == 1, "only ali was added");
    check(manager.getAdminCount() == 0, "no admin");
}

void testPasswordsAreHashed() {
    UserManager manager;
    manager.registerUser("ali", "samepass1", ROLE_COMMUTER);
    manager.registerUser("sara", "samepass1", ROLE_COMMUTER);
    manager.registerUser("omar", "otherpass1", ROLE_COMMUTER);

    long long ali = manager.findUser("ali")->passwordHash;
    long long sara = manager.findUser("sara")->passwordHash;
    long long omar = manager.findUser("omar")->passwordHash;
    check(ali != 0, "a hash was stored");
    check(ali != sara, "same password gives different hashes for different users");
    check(ali != omar, "different passwords give different hashes");

    UserManager other;
    other.registerUser("ali", "samepass1", ROLE_COMMUTER);
    check(other.findUser("ali")->passwordHash == ali, "hash is the same every time");
}

void testManyUsers() {
    UserManager manager;
    int added = 0;
    for (int i = 0; i < 5000; i++) {
        string name = "user" + to_string(i);
        if (manager.registerUser(name, "password" + to_string(i), i % 10 == 0 ? ROLE_ADMIN : ROLE_COMMUTER) == REGISTER_OK) {
            added++;
        }
    }
    check(added == 5000, "5000 users registered");
    check(manager.getUserCount() == 5000, "5000 users counted");
    check(manager.getAdminCount() == 500, "500 admins");
    check(manager.hasUser("user4999") && manager.hasUser("USER0"), "lookups work in a big table");
    check(!manager.hasUser("user5000"), "a user that was never added is not there");
}

int main() {
    testRegisterAndFind();
    testNamesAreNotCaseSensitive();
    testBadUsernames();
    testBadPasswordsAndRoles();
    testPasswordsAreHashed();
    testManyUsers();

    if (failures == 0) {
        cout << "test_user_manager: all passed" << endl;
        return 0;
    }
    cout << "test_user_manager: " << failures << " failed" << endl;
    return 1;
}
