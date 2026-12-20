#pragma once
#include <string>
using namespace std;

bool readLine(const string& prompt, string& text);
bool readNumber(const string& prompt, int low, int high, int& value);
string trimText(const string& text);
string lowerOf(const string& text);
string todayDate();
