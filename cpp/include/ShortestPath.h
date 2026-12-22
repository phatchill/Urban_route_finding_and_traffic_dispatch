#pragma once
#include <vector>
#include "graph.h"

enum class WeightMode {
    LENGTH, 
    TIME,   
    COST   
};

struct BFResult {
    bool hasNegCycle = false;     
    std::vector<double> dist;     
    std::vector<int> trace;       
};

// Time complexity:  O(V * E)
// Space complexity: O(V)
BFResult bellmanFord(const Graph& g, int start, WeightMode mode);

// Hàm phụ: lần ngược từ target về start dựa vào BFResult
// Time complexity:  O(V)
// Space complexity: O(V)
std::vector<int> reconstructPath(const BFResult& res, int start, int target);