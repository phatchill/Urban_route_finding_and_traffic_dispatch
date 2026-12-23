#include "../include/bellman_ford.h"
#include <algorithm>

//Func to give right number
static double getWeight(const Arc& a, WeightMode mode) {
    switch (mode) {
        case WeightMode::LENGTH: return a.length;
        case WeightMode::TIME:   return a.travelTime;
        case WeightMode::COST:   return a.travelTime + a.rebate;
    }
    return a.length;
}

// Time complexity:  O(V * E)
// Space complexity: O(V)
BFResult bellmanFord(const Graph& g, int start, WeightMode mode) {
    int V = static_cast<int>(g.nodes.size());
    const double INF = 1e18;

    BFResult res;
    res.dist.assign(V, INF);
    res.trace.assign(V, -1);

    if (!g.valid(start)) return res;

    res.dist[start] = 0.0;

    // 1. Nới lỏng tối đa V - 1 lượt
    for (int iter = 0; iter < V - 1; ++iter) {
        bool updated = false;
        for (const auto& a : g.arcs) {
            double w = getWeight(a, mode);
            if (res.dist[a.from] < INF && res.dist[a.from] + w < res.dist[a.to]) {
                res.dist[a.to] = res.dist[a.from] + w;
                res.trace[a.to] = a.from;
                updated = true;
            }
        }
        // Không có cạnh nào cập nhật thêm => dừng sớm, chắc chắn không có chu trình âm
        if (!updated) return res;
    }

    // 2. Lượt thứ V: kiểm tra chu trình âm
    for (const auto& a : g.arcs) {
        double w = getWeight(a, mode);
        if (res.dist[a.from] < INF && res.dist[a.from] + w < res.dist[a.to]) {
            res.hasNegCycle = true;
            break;
        }
    }

    return res;
}

// Time complexity:  O(V)
// Space complexity: O(V)
std::vector<int> reconstructPath(const BFResult& res, int start, int target) {
    std::vector<int> path;
    if (res.hasNegCycle) return path;
    if (target < 0 || target >= static_cast<int>(res.dist.size())) return path;
    if (res.dist[target] >= 1e18) return path;

    for (int v = target; v != -1; v = res.trace[v]) {
        path.push_back(v);
        if (v == start) break;
    }
    std::reverse(path.begin(), path.end());
    return path;
}
