#include <iostream>
#include <ctime>
#include <cstdlib>
#include "Console.h"

string trimText(const string& text) {
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' || text[end] == '\r')) {
        end--;
    }
    return text.substr(start, end - start + 1);
}

string lowerOf(const string& text) {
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

bool readLine(const string& prompt, string& text) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << endl;
        return false;
    }
    text = trimText(line);
    return true;
}

bool readNumber(const string& prompt, int low, int high, int& value) {
    while (true) {
        string text;
        if (!readLine(prompt, text)) {
            return false;
        }
        bool valid = text.length() > 0 && text.length() < 9;
        for (int i = 0; i < (int)text.length() && valid; i++) {
            if (text[i] < '0' || text[i] > '9') {
                valid = false;
            }
        }
        if (valid) {
            int number = atoi(text.c_str());
            if (number >= low && number <= high) {
                value = number;
                return true;
            }
        }
        cout << "Please enter a number from " << low << " to " << high << endl;
    }
}

string todayDate() {
    time_t now = time(nullptr);
    tm* parts = localtime(&now);
    string result = "";
    int year = parts->tm_year + 1900;
    int month = parts->tm_mon + 1;
    int day = parts->tm_mday;
    result = to_string(year) + "-";
    if (month < 10) {
        result = result + "0";
    }
    result = result + to_string(month) + "-";
    if (day < 10) {
        result = result + "0";
    }
    result = result + to_string(day);
    return result;
}
