#pragma once
#include <vector>
#include "graph.h"
#include "ShortestPath.h" // Tái sử dụng enum class WeightMode

struct FWResult {
    bool hasNegCycle = false;                   // true nếu có đỉnh i có dist[i][i] < 0
    std::vector<std::vector<double>> dist;      // dist[u][v] = khoảng cách nhỏ nhất từ u tới v
    std::vector<std::vector<int>> next;         // next[u][v] = đỉnh kế tiếp sau u trên đường u -> v
};

// Time complexity:  O(V^3)
// Space complexity: O(V^2)
FWResult floydWarshall(const Graph& g, WeightMode mode);

// Lần ngược đường đi từ start tới target dựa vào FWResult
// Time complexity:  O(V)
// Space complexity: O(V)
std::vector<int> reconstructFWPath(const FWResult& res, int start, int target);