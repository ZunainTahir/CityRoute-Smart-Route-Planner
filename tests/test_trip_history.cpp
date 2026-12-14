#include <iostream>
#include <fstream>
#include <string>
#include "TripHistory.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

bool nearlyEqual(double a, double b) {
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    return diff < 0.001;
}

void fillHistory(TripHistory& history) {
    history.addTrip("ali", "Saddar", "Blue Area", 12.5, 25.5, "2026-12-01 09:30");
    history.addTrip("sara", "Mall Road", "Murree Road", 3.25, 8, "2026-12-01 10:00");
    history.addTrip("ali", "Blue Area", "Faisal Mosque", 4.5, 11, "2026-12-02 18:45");
    history.addTrip("ali", "Faisal Mosque", "Saddar", 14, 30.5, "2026-12-03 08:15");
}

void testAddAndCount() {
    TripHistory history;
    check(history.getTripCount() == 0, "starts empty");
    fillHistory(history);
    check(history.getTripCount() == 4, "four trips in total");
    check(history.countFor("ali") == 3, "ali has three trips");
    check(history.countFor("ALI") == 3, "the name ignores case");
    check(history.countFor("sara") == 1, "sara has one trip");
    check(history.countFor("nobody") == 0, "nobody has none");
}

void testGetTripsFor() {
    TripHistory history;
    fillHistory(history);
    Trip results[10];

    int n = history.getTripsFor("Ali", results, 10);
    check(n == 3, "three trips for ali");
    check(results[0].from == "Saddar" && results[0].to == "Blue Area", "first trip is the oldest");
    check(nearlyEqual(results[0].distanceKm, 12.5) && nearlyEqual(results[0].timeMin, 25.5), "numbers are kept");
    check(results[0].date == "2026-12-01 09:30", "date is kept");
    check(results[2].from == "Faisal Mosque", "last trip is the newest");

    check(history.getTripsFor("ali", results, 2) == 2, "the list stops at the size given");
    check(history.getTripsFor("ali", results, 0) == 0, "size 0 gives nothing");
    check(history.getTripsFor("nobody", results, 10) == 0, "nobody has no trips");
}

void testDeleteTrip() {
    TripHistory history;
    fillHistory(history);
    Trip results[10];

    check(!history.deleteTrip("ali", 0), "number 0 is not valid");
    check(!history.deleteTrip("ali", 4), "ali only has three trips");
    check(!history.deleteTrip("nobody", 1), "unknown user");

    check(history.deleteTrip("ali", 2), "delete ali's second trip");
    check(history.countFor("ali") == 2, "two left");
    history.getTripsFor("ali", results, 10);
    check(results[0].from == "Saddar" && results[1].from == "Faisal Mosque", "the middle trip is gone and the order is kept");
    check(history.countFor("sara") == 1, "sara is not touched");

    check(history.deleteTrip("ali", 1), "delete the first");
    check(history.deleteTrip("ali", 1), "delete the last one");
    check(history.countFor("ali") == 0, "ali has none left");
    check(history.getTripCount() == 1, "only sara's trip is left");
}

void testDeleteAllFor() {
    TripHistory history;
    fillHistory(history);
    check(history.deleteAllFor("ALI") == 3, "three of ali's trips are removed");
    check(history.getTripCount() == 1, "one trip left");
    check(history.countFor("sara") == 1, "it is sara's");
    check(history.deleteAllFor("ali") == 0, "nothing more to remove");
}

void testSaveAndLoad() {
    TripHistory history;
    fillHistory(history);
    check(history.saveToFile("test_trips.txt"), "trips are saved");

    TripHistory other;
    check(other.loadFromFile("test_trips.txt") == 4, "four trips are loaded");
    check(other.getTripCount() == 4, "four trips in the new history");
    check(other.countFor("ali") == 3 && other.countFor("sara") == 1, "trips belong to the right users");

    Trip results[10];
    other.getTripsFor("ali", results, 10);
    check(results[1].from == "Blue Area" && results[1].to == "Faisal Mosque", "names are kept");
    check(nearlyEqual(results[1].distanceKm, 4.5) && nearlyEqual(results[1].timeMin, 11), "numbers are kept");
    check(results[1].date == "2026-12-02 18:45", "date is kept");
}

void testBarsInNamesAreCleaned() {
    TripHistory history;
    history.addTrip("ali", "Saddar|Rawalpindi", "Blue|Area", 1, 2, "2026-12-05 10:00");
    history.saveToFile("test_trips_bars.txt");

    TripHistory other;
    check(other.loadFromFile("test_trips_bars.txt") == 1, "the trip with bars in the names loads");
    Trip results[2];
    other.getTripsFor("ali", results, 2);
    check(results[0].from == "Saddar Rawalpindi" && results[0].to == "Blue Area", "bars became spaces");
}

void testLoadSkipsBadLines() {
    ofstream out("test_trips_bad.txt");
    out << "ali|Saddar|Blue Area|12.5|25|2026-12-01" << endl;
    out << "no bars at all" << endl;
    out << "ali|only|three|fields" << endl;
    out << "ali|one|two|3|4|5|6" << endl;
    out << "|nobody|Blue Area|1|2|2026-12-01" << endl;
    out << "" << endl;
    out << "sara|Mall Road|Murree Road|3|8|2026-12-02" << endl;
    out.close();

    TripHistory history;
    check(history.loadFromFile("test_trips_bad.txt") == 2, "only the two good lines are loaded");
    check(history.countFor("ali") == 1 && history.countFor("sara") == 1, "one trip each");
}

void testMissingAndBadPaths() {
    TripHistory history;
    check(history.loadFromFile("this_file_is_not_here.txt") == -1, "missing file gives -1");
    fillHistory(history);
    check(!history.saveToFile("no_such_folder/trips.txt"), "saving into a missing folder fails");
    check(history.getTripCount() == 4, "a failed save changes nothing");
}

void testGrows() {
    TripHistory history;
    for (int i = 0; i < 1000; i++) {
        history.addTrip(i % 2 == 0 ? "even" : "odd", "A" + to_string(i), "B" + to_string(i), i, i * 2, "2026-12-01");
    }
    check(history.getTripCount() == 1000, "1000 trips stored");
    check(history.countFor("even") == 500 && history.countFor("odd") == 500, "500 each");

    Trip results[600];
    int n = history.getTripsFor("odd", results, 600);
    check(n == 500 && results[0].from == "A1" && results[499].from == "A999", "the order is kept in a big list");
}

int main() {
    testAddAndCount();
    testGetTripsFor();
    testDeleteTrip();
    testDeleteAllFor();
    testSaveAndLoad();
    testBarsInNamesAreCleaned();
    testLoadSkipsBadLines();
    testMissingAndBadPaths();
    testGrows();

    if (failures == 0) {
        cout << "test_trip_history: all passed" << endl;
        return 0;
    }
    cout << "test_trip_history: " << failures << " failed" << endl;
    return 1;
}
