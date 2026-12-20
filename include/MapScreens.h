#pragma once
#include "AppState.h"

void updateCentre(AppState& app);
bool chooseLocation(AppState& app, const string& label, string& name, int& node);
void searchScreen(AppState& app);
void routeScreen(AppState& app);
void tripPlannerScreen(AppState& app);
void closeRoadScreen(AppState& app, bool close);
void statsScreen(AppState& app);
void performanceScreen(AppState& app);
void reloadMapScreen(AppState& app);
