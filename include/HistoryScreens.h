#pragma once
#include "AppState.h"

void saveTripRecord(AppState& app, const string& from, const string& to, double km, double minutes);
void historyScreen(AppState& app);
void recentSearchesScreen(AppState& app);
