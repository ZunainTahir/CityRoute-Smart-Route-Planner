#pragma once
#include <string>
#include "ArrayQueue.h"
using namespace std;

class RecentSearches {
private:
    ArrayQueue<string> queue;
    int maxItems;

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

public:
    RecentSearches(int limit = 5) {
        maxItems = limit;
        if (maxItems < 1) {
            maxItems = 1;
        }
    }

    void add(const string& text) {
        if (text == "") {
            return;
        }

        int total = queue.size();
        string* keep = new string[total + 1];
        int kept = 0;
        string item;
        for (int i = 0; i < total; i++) {
            queue.dequeue(item);
            if (lowerText(item) != lowerText(text)) {
                keep[kept] = item;
                kept++;
            }
        }

        int startAt = 0;
        if (kept >= maxItems) {
            startAt = kept - maxItems + 1;
        }
        for (int i = startAt; i < kept; i++) {
            queue.enqueue(keep[i]);
        }
        queue.enqueue(text);
        delete[] keep;
    }

    int getAll(string results[], int maxResults) {
        int total = queue.size();
        string* ordered = new string[total + 1];
        string item;
        for (int i = 0; i < total; i++) {
            queue.dequeue(item);
            ordered[i] = item;
            queue.enqueue(item);
        }

        int given = 0;
        for (int i = total - 1; i >= 0 && given < maxResults; i--) {
            results[given] = ordered[i];
            given++;
        }
        delete[] ordered;
        return given;
    }

    int size() const {
        return queue.size();
    }

    void clear() {
        queue.clear();
    }
};
