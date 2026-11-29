#include <iostream>
#include <string>
#include "Utils.h"
using namespace std;

int failures = 0;

void check(bool ok, string name) {
    if (!ok) {
        cout << "FAILED: " << name << endl;
        failures++;
    }
}

void testSamePoint() {
    check(Utils::haversineKm(33.6844, 73.0479, 33.6844, 73.0479) == 0, "same point is 0");
}

void testOneDegree() {
    double lat = Utils::haversineKm(0, 0, 1, 0);
    double lon = Utils::haversineKm(0, 0, 0, 1);
    check(lat > 111.1 && lat < 111.3, "one degree of latitude");
    check(lon > 111.1 && lon < 111.3, "one degree of longitude at the equator");
}

void testLongitudeShrinks() {
    double d = Utils::haversineKm(60, 10, 60, 11);
    check(d > 55.4 && d < 55.8, "one degree of longitude at 60 degrees north");
}

void testSymmetric() {
    double a = Utils::haversineKm(33.6844, 73.0479, 33.5651, 73.0169);
    double b = Utils::haversineKm(33.5651, 73.0169, 33.6844, 73.0479);
    double diff = a - b;
    if (diff < 0) {
        diff = -diff;
    }
    check(diff < 0.000001, "distance is the same in both directions");
}

void testTwinCities() {
    double d = Utils::haversineKm(33.6844, 73.0479, 33.5651, 73.0169);
    check(d > 13.0 && d < 14.2, "Islamabad to Rawalpindi is about 13.5 km");
}

int main() {
    testSamePoint();
    testOneDegree();
    testLongitudeShrinks();
    testSymmetric();
    testTwinCities();

    if (failures == 0) {
        cout << "test_utils: all passed" << endl;
        return 0;
    }
    cout << "test_utils: " << failures << " failed" << endl;
    return 1;
}
