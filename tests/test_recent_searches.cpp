#include <iostream>
#include <string>
#include "RecentSearches.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void testNewestFirst() {
    RecentSearches recent(5);
    check(recent.size() == 0, "starts empty");

    recent.add("Saddar");
    recent.add("Blue Area");
    recent.add("Faisal Mosque");
    check(recent.size() == 3, "three searches");

    string results[10];
    int n = recent.getAll(results, 10);
    check(n == 3, "three listed");
    check(results[0] == "Faisal Mosque" && results[1] == "Blue Area" && results[2] == "Saddar", "newest first");

    n = recent.getAll(results, 10);
    check(n == 3 && results[0] == "Faisal Mosque", "listing twice gives the same answer");
    check(recent.size() == 3, "listing does not remove anything");
}

void testOldestIsDropped() {
    RecentSearches recent(3);
    recent.add("one");
    recent.add("two");
    recent.add("three");
    recent.add("four");
    recent.add("five");

    string results[10];
    int n = recent.getAll(results, 10);
    check(n == 3 && recent.size() == 3, "only three are kept");
    check(results[0] == "five" && results[1] == "four" && results[2] == "three", "the two oldest were dropped");
}

void testRepeatMovesToTheFront() {
    RecentSearches recent(5);
    recent.add("Saddar");
    recent.add("Blue Area");
    recent.add("Mall Road");
    recent.add("saddar");

    string results[10];
    int n = recent.getAll(results, 10);
    check(n == 3, "the repeat did not add a fourth entry");
    check(results[0] == "saddar", "the repeat is now the newest and keeps its new spelling");
    check(results[1] == "Mall Road" && results[2] == "Blue Area", "the others keep their order");
}

void testRepeatWhenFull() {
    RecentSearches recent(3);
    recent.add("a1");
    recent.add("b2");
    recent.add("c3");
    recent.add("B2");

    string results[10];
    int n = recent.getAll(results, 10);
    check(n == 3, "still three entries");
    check(results[0] == "B2" && results[1] == "c3" && results[2] == "a1", "nothing was dropped by a repeat");
}

void testEmptyText() {
    RecentSearches recent(5);
    recent.add("");
    check(recent.size() == 0, "empty text is ignored");
}

void testLimitOfResults() {
    RecentSearches recent(5);
    recent.add("one");
    recent.add("two");
    recent.add("three");

    string results[10];
    check(recent.getAll(results, 2) == 2, "the list stops at the size given");
    check(results[0] == "three" && results[1] == "two", "the two newest");
    check(recent.getAll(results, 0) == 0, "size 0 gives nothing");
    check(recent.size() == 3, "the queue is unchanged");
}

void testClear() {
    RecentSearches recent(5);
    recent.add("one");
    recent.add("two");
    recent.clear();
    check(recent.size() == 0, "clear empties it");
    recent.add("three");
    string results[5];
    check(recent.getAll(results, 5) == 1 && results[0] == "three", "it works after clear");
}

void testLimitOne() {
    RecentSearches recent(1);
    recent.add("one");
    recent.add("two");
    string results[5];
    check(recent.getAll(results, 5) == 1 && results[0] == "two", "a limit of one keeps the newest");

    RecentSearches zero(0);
    zero.add("one");
    zero.add("two");
    check(zero.size() == 1, "a limit of zero is treated as one");
}

void testBigLimit() {
    RecentSearches recent(40);
    for (int i = 0; i < 100; i++) {
        recent.add("search " + to_string(i));
    }
    check(recent.size() == 40, "forty are kept");

    string results[50];
    int n = recent.getAll(results, 50);
    check(n == 40, "forty listed");
    check(results[0] == "search 99" && results[39] == "search 60", "the newest forty in order");
}

int main() {
    testNewestFirst();
    testOldestIsDropped();
    testRepeatMovesToTheFront();
    testRepeatWhenFull();
    testEmptyText();
    testLimitOfResults();
    testClear();
    testLimitOne();
    testBigLimit();

    if (failures == 0) {
        cout << "test_recent_searches: all passed" << endl;
        return 0;
    }
    cout << "test_recent_searches: " << failures << " failed" << endl;
    return 1;
}
