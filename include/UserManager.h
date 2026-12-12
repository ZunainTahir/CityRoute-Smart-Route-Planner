#pragma once
#include <string>
#include <unordered_map>
using namespace std;

const string ROLE_COMMUTER = "commuter";
const string ROLE_ADMIN = "admin";

const int REGISTER_OK = 0;
const int REGISTER_BAD_USERNAME = 1;
const int REGISTER_BAD_PASSWORD = 2;
const int REGISTER_BAD_ROLE = 3;
const int REGISTER_NAME_TAKEN = 4;

struct User {
    string username;
    long long passwordHash;
    string role;

    User() {
        username = "";
        passwordHash = 0;
        role = "";
    }
};

class UserManager {
private:
    unordered_map<string, User> users;

    string makeKey(const string& username) const {
        string key = "";
        int len = username.length();
        for (int i = 0; i < len; i++) {
            char c = username[i];
            if (c >= 'A' && c <= 'Z') {
                c = (char)(c + 32);
            }
            key = key + c;
        }
        return key;
    }

    bool validUsername(const string& username) const {
        int len = username.length();
        if (len < 3 || len > 20) {
            return false;
        }
        for (int i = 0; i < len; i++) {
            char c = username[i];
            bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            bool digit = c >= '0' && c <= '9';
            if (!letter && !digit && c != '_') {
                return false;
            }
        }
        return true;
    }

    bool validPassword(const string& password) const {
        return password.length() >= 6;
    }

    long long hashPassword(const string& key, const string& password) const {
        string text = key + ":" + password;
        long long hash = 5381;
        int len = text.length();
        for (int i = 0; i < len; i++) {
            hash = (hash * 131 + text[i]) % 1000000007;
        }
        return hash;
    }

public:
    int registerUser(const string& username, const string& password, const string& role) {
        if (!validUsername(username)) {
            return REGISTER_BAD_USERNAME;
        }
        if (!validPassword(password)) {
            return REGISTER_BAD_PASSWORD;
        }
        if (role != ROLE_COMMUTER && role != ROLE_ADMIN) {
            return REGISTER_BAD_ROLE;
        }

        string key = makeKey(username);
        if (users.find(key) != users.end()) {
            return REGISTER_NAME_TAKEN;
        }

        User user;
        user.username = username;
        user.passwordHash = hashPassword(key, password);
        user.role = role;
        users[key] = user;
        return REGISTER_OK;
    }

    bool hasUser(const string& username) const {
        return users.find(makeKey(username)) != users.end();
    }

    const User* findUser(const string& username) const {
        unordered_map<string, User>::const_iterator found = users.find(makeKey(username));
        if (found == users.end()) {
            return nullptr;
        }
        return &found->second;
    }

    int getUserCount() const {
        return users.size();
    }

    int getAdminCount() const {
        int total = 0;
        unordered_map<string, User>::const_iterator it = users.begin();
        while (it != users.end()) {
            if (it->second.role == ROLE_ADMIN) {
                total++;
            }
            ++it;
        }
        return total;
    }
};
