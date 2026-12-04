#include "OSMParser.h"
#include "Utils.h"
#include <cstdlib>

string replaceAll(string text, const string& from, const string& to) {
    size_t pos = text.find(from);
    while (pos != string::npos) {
        text.replace(pos, from.length(), to);
        pos = text.find(from, pos + to.length());
    }
    return text;
}

string OSMParser::getAttribute(const string& line, const string& name) const {
    string quotes = "\"'";
    for (int q = 0; q < 2; q++) {
        char quote = quotes[q];
        string key = " " + name + "=" + quote;
        size_t start = line.find(key);
        if (start != string::npos) {
            start = start + key.length();
            size_t end = line.find(quote, start);
            if (end != string::npos) {
                return line.substr(start, end - start);
            }
        }
    }
    return "";
}

string OSMParser::decodeEntities(const string& text) const {
    string result = text;
    result = replaceAll(result, "&lt;", "<");
    result = replaceAll(result, "&gt;", ">");
    result = replaceAll(result, "&quot;", "\"");
    result = replaceAll(result, "&apos;", "'");
    result = replaceAll(result, "&amp;", "&");
    return result;
}

double OSMParser::speedForType(const string& highway) const {
    if (highway == "motorway") return 100;
    if (highway == "motorway_link") return 60;
    if (highway == "trunk") return 70;
    if (highway == "trunk_link") return 50;
    if (highway == "primary") return 50;
    if (highway == "primary_link") return 40;
    if (highway == "secondary") return 40;
    if (highway == "secondary_link") return 35;
    if (highway == "tertiary") return 35;
    if (highway == "tertiary_link") return 30;
    if (highway == "unclassified") return 30;
    if (highway == "residential") return 25;
    if (highway == "living_street") return 15;
    if (highway == "service") return 15;
    if (highway == "road") return 25;
    return 0;
}

bool OSMParser::canDrive(const WayInfo& way) const {
    if (speedForType(way.highway) == 0) {
        return false;
    }
    if (way.motorVehicle != "") {
        return way.motorVehicle != "no" && way.motorVehicle != "private";
    }
    return way.access != "no" && way.access != "private";
}

bool OSMParser::isReversed(const WayInfo& way) const {
    return way.oneway == "-1" || way.oneway == "reverse";
}

bool OSMParser::isOneWay(const WayInfo& way) const {
    if (way.oneway == "yes" || way.oneway == "true" || way.oneway == "1") {
        return true;
    }
    if (isReversed(way)) {
        return true;
    }
    if (way.oneway == "no") {
        return false;
    }
    if (way.junction == "roundabout") {
        return true;
    }
    if (way.highway == "motorway" || way.highway == "motorway_link") {
        return true;
    }
    return false;
}

bool OSMParser::readNextWay(ifstream& file, WayInfo& way) const {
    string line;
    bool insideWay = false;

    while (getline(file, line)) {
        if (!insideWay) {
            if (line.find("<way ") == string::npos) {
                continue;
            }
            insideWay = true;
            way.clear();
            size_t closing = line.rfind('>');
            if (closing != string::npos && closing > 0 && line[closing - 1] == '/') {
                return true;
            }
            continue;
        }

        if (line.find("<nd ") != string::npos) {
            string refText = getAttribute(line, "ref");
            if (refText != "" && way.refCount < MAX_WAY_NODES) {
                way.refs[way.refCount] = atoll(refText.c_str());
                way.refCount++;
            }
        } else if (line.find("<tag ") != string::npos) {
            string key = getAttribute(line, "k");
            string value = getAttribute(line, "v");
            if (key == "highway") {
                way.highway = value;
            } else if (key == "name") {
                way.name = decodeEntities(value);
            } else if (key == "oneway") {
                way.oneway = value;
            } else if (key == "junction") {
                way.junction = value;
            } else if (key == "access") {
                way.access = value;
            } else if (key == "motor_vehicle") {
                way.motorVehicle = value;
            }
        } else if (line.find("</way>") != string::npos) {
            return true;
        }
    }
    return false;
}

int OSMParser::loadNodesFiltered(const string& filename, Graph& graph, bool onlyRoadNodes) {
    ifstream file(filename.c_str());
    if (!file.is_open()) {
        return -1;
    }

    int added = 0;
    string line;
    while (getline(file, line)) {
        if (line.find("<node ") == string::npos) {
            continue;
        }

        string idText = getAttribute(line, "id");
        string latText = getAttribute(line, "lat");
        string lonText = getAttribute(line, "lon");
        if (idText == "" || latText == "" || lonText == "") {
            continue;
        }

        long long id = atoll(idText.c_str());
        double lat = atof(latText.c_str());
        double lon = atof(lonText.c_str());
        if (id == 0 || lat < -90 || lat > 90 || lon < -180 || lon > 180) {
            continue;
        }
        if (onlyRoadNodes && roadNodes.find(id) == roadNodes.end()) {
            continue;
        }

        int before = graph.getNodeCount();
        graph.addNode(id, lat, lon);
        if (graph.getNodeCount() > before) {
            added++;
        }
    }

    file.close();
    return added;
}

bool OSMParser::markRoadNodes(const string& filename) {
    ifstream file(filename.c_str());
    if (!file.is_open()) {
        return false;
    }

    WayInfo way;
    while (readNextWay(file, way)) {
        if (!canDrive(way)) {
            continue;
        }
        for (int i = 0; i < way.refCount; i++) {
            roadNodes[way.refs[i]] = 1;
        }
    }

    file.close();
    return true;
}

int OSMParser::addRoads(const string& filename, Graph& graph) {
    ifstream file(filename.c_str());
    if (!file.is_open()) {
        return -1;
    }

    int added = 0;
    WayInfo way;
    while (readNextWay(file, way)) {
        if (!canDrive(way)) {
            continue;
        }

        double speed = speedForType(way.highway);
        bool oneWay = isOneWay(way);
        bool reversed = isReversed(way);
        string roadName = way.name;
        if (roadName == "") {
            roadName = way.highway;
        }

        for (int i = 0; i + 1 < way.refCount; i++) {
            int from = graph.indexOfOsmId(way.refs[i]);
            int to = graph.indexOfOsmId(way.refs[i + 1]);
            if (from == -1 || to == -1) {
                continue;
            }
            if (reversed) {
                int temp = from;
                from = to;
                to = temp;
            }

            const Node* a = graph.getNode(from);
            const Node* b = graph.getNode(to);
            double km = Utils::haversineKm(a->lat, a->lon, b->lat, b->lon);
            double minutes = km / speed * 60;
            if (graph.addEdge(from, to, km, minutes, roadName, oneWay)) {
                added++;
            }
        }
    }

    file.close();
    return added;
}

int OSMParser::loadNodes(const string& filename, Graph& graph) {
    return loadNodesFiltered(filename, graph, false);
}

int OSMParser::loadMap(const string& filename, Graph& graph) {
    roadNodes.clear();
    if (!markRoadNodes(filename)) {
        return -1;
    }
    loadNodesFiltered(filename, graph, true);
    return addRoads(filename, graph);
}
