#pragma once
#include "graph.h"

struct Route {
    bool found = false;
    int turns = 0;
    double length = 0;
    std::vector<int> path;
};

Route fewestSegments(const Graph& g, int s, int t);
Route fewestTurns(const Graph& g, int s, int t, double thresholdDeg = 45.0);
std::vector<bool> reachableFrom(const Graph& g, int s);
std::vector<std::vector<int>> connectedComponents(const Graph& g);
