#pragma once
#include <string>
#include <fstream>
#include <cstdlib>
using namespace std;

struct Trip {
    string username;
    string from;
    string to;
    double distanceKm;
    double timeMin;
    string date;

    Trip() {
        username = "";
        from = "";
        to = "";
        distanceKm = 0;
        timeMin = 0;
        date = "";
    }
};

class TripHistory {
private:
    Trip* trips;
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        Trip* bigger = new Trip[newCapacity];
        for (int i = 0; i < count; i++) {
            bigger[i] = trips[i];
        }
        delete[] trips;
        trips = bigger;
        capacity = newCapacity;
    }

    string lowerText(const string& text) const {
        string result = "";
        int len = text.length();
        for (int i = 0; i < len; i++) {
            char c = text[i];
            if (c >= 'A' && c <= 'Z') {
                c = (char)(c + 32);
            }
            result = result + c;
        }
        return result;
    }

    string cleanText(const string& text) const {
        string result = "";
        int len = text.length();
        for (int i = 0; i < len; i++) {
            char c = text[i];
            if (c == '|' || c == '\n' || c == '\r') {
                c = ' ';
            }
            result = result + c;
        }
        return result;
    }

    bool sameUser(const string& a, const string& b) const {
        return lowerText(a) == lowerText(b);
    }

    bool splitLine(const string& line, string fields[], int expected) const {
        int bars = 0;
        int len = line.length();
        for (int i = 0; i < len; i++) {
            if (line[i] == '|') {
                bars++;
            }
        }
        if (bars != expected - 1) {
            return false;
        }

        size_t start = 0;
        for (int i = 0; i < expected - 1; i++) {
            size_t bar = line.find('|', start);
            fields[i] = line.substr(start, bar - start);
            start = bar + 1;
        }
        fields[expected - 1] = line.substr(start);
        string& last = fields[expected - 1];
        if (last.length() > 0 && last[last.length() - 1] == '\r') {
            last = last.substr(0, last.length() - 1);
        }
        return true;
    }

public:
    TripHistory() {
        capacity = 50;
        count = 0;
        trips = new Trip[capacity];
    }

    ~TripHistory() {
        delete[] trips;
    }

    TripHistory(const TripHistory&) = delete;
    TripHistory& operator=(const TripHistory&) = delete;

    void addTrip(const string& username, const string& from, const string& to,
                 double distanceKm, double timeMin, const string& date) {
        if (count == capacity) {
            grow();
        }
        trips[count].username = cleanText(username);
        trips[count].from = cleanText(from);
        trips[count].to = cleanText(to);
        trips[count].distanceKm = distanceKm;
        trips[count].timeMin = timeMin;
        trips[count].date = cleanText(date);
        count++;
    }

    int getTripCount() const {
        return count;
    }

    int countFor(const string& username) const {
        int total = 0;
        for (int i = 0; i < count; i++) {
            if (sameUser(trips[i].username, username)) {
                total++;
            }
        }
        return total;
    }

    int getTripsFor(const string& username, Trip results[], int maxResults) const {
        int given = 0;
        for (int i = 0; i < count && given < maxResults; i++) {
            if (sameUser(trips[i].username, username)) {
                results[given] = trips[i];
                given++;
            }
        }
        return given;
    }

    bool deleteTrip(const string& username, int number) {
        if (number < 1) {
            return false;
        }
        int seen = 0;
        for (int i = 0; i < count; i++) {
            if (sameUser(trips[i].username, username)) {
                seen++;
                if (seen == number) {
                    for (int j = i; j + 1 < count; j++) {
                        trips[j] = trips[j + 1];
                    }
                    count--;
                    return true;
                }
            }
        }
        return false;
    }

    int deleteAllFor(const string& username) {
        int kept = 0;
        for (int i = 0; i < count; i++) {
            if (!sameUser(trips[i].username, username)) {
                trips[kept] = trips[i];
                kept++;
            }
        }
        int removed = count - kept;
        count = kept;
        return removed;
    }

    bool saveToFile(const string& filename) const {
        ofstream file(filename.c_str());
        if (!file.is_open()) {
            return false;
        }
        for (int i = 0; i < count; i++) {
            file << trips[i].username << "|" << trips[i].from << "|" << trips[i].to << "|"
                 << trips[i].distanceKm << "|" << trips[i].timeMin << "|" << trips[i].date << endl;
        }
        file.close();
        return true;
    }

    int loadFromFile(const string& filename) {
        ifstream file(filename.c_str());
        if (!file.is_open()) {
            return -1;
        }

        int loaded = 0;
        string line;
        string fields[6];
        while (getline(file, line)) {
            if (!splitLine(line, fields, 6)) {
                continue;
            }
            if (fields[0] == "") {
                continue;
            }
            addTrip(fields[0], fields[1], fields[2], atof(fields[3].c_str()), atof(fields[4].c_str()), fields[5]);
            loaded++;
        }

        file.close();
        return loaded;
    }
};
