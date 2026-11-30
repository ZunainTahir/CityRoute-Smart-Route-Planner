#include "Utils.h"
#include <cmath>
using namespace std;

double Utils::haversineKm(double lat1, double lon1, double lat2, double lon2) {
    double pi = 3.14159265358979323846;
    double dLat = (lat2 - lat1) * pi / 180.0;
    double dLon = (lon2 - lon1) * pi / 180.0;
    double a = sin(dLat / 2) * sin(dLat / 2) +
               cos(lat1 * pi / 180.0) * cos(lat2 * pi / 180.0) *
               sin(dLon / 2) * sin(dLon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
    return EARTH_RADIUS_KM * c;
}
